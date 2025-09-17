#include <iostream>
#include<math.h>
#include <random>
#include <ctime>
using namespace std;
#include <vector>
#include<numeric>
#include <fstream>
#include<iomanip>
#include <cmath> // 包含std::pow
#include <iostream>
#include <iomanip>

/*面向过程的编程*/

/*定义无风险利率、敲定价、当前价、波动率、到期时间和曲线数量，论文中假设无股息派发,定义后函数形式会更简洁*/
#define risk_free_rate 0.05//一般认为连续的无风险利率就是利息力
#define strike_price 100.0
#define share_price 100.0
#define volatility 0.2
#define time_span 1.0/12.0
#define scenarios 50000

/*计算delta的函数*/
double delta(double S_0)
{
    double d1 = (log(S_0 / strike_price) + (risk_free_rate + volatility * volatility *0.5) * time_span) / (volatility * sqrt(time_span));
    double deltaa = 0.5 * (1.0 + erf(d1 / sqrt(2.0)));
    return deltaa;
}

/*计算欧式期权价格的函数*/
double BlackScholesCall(double S) 
{
    double d1, d2, callPrice;
    d1 = (log(S / strike_price) + (risk_free_rate + volatility * volatility / 2.0) * time_span) / (volatility * sqrt(time_span));
    d2 = d1 - volatility * sqrt(time_span);
    double cdfd_1 = 0.5 * (1.0 + erf(d1 / sqrt(2.0)));
    double cdfd_2 = 0.5 * (1.0 + erf(d2 / sqrt(2.0)));
    callPrice = share_price * cdfd_1 - strike_price * exp(-risk_free_rate * time_span) * cdfd_2;
    return callPrice;
}

/*生成满足正态分布随机数*/
random_device rd;
mt19937 gen(static_cast<mt19937::result_type>(time(nullptr)));
double generateNormalRandom()
{
    normal_distribution<double> dist(0.0, 1.0);
    return dist(gen);
}

/*生成满足对冲需求的股价分布,对冲N次有（N+1）个点*/
std::vector<double> brownianBridge(int N) {
    std::vector<double> path(10000,0);
    path[0] = share_price;
    double dt = double(time_span/double(N));
    for (int i = 1; i < N + 1; i++) 
    {
        path[i] = path[i- 1]* exp(generateNormalRandom() * sqrt(dt) * volatility+dt * (risk_free_rate - volatility * volatility *0.5));
    }
    return path;
}

/*欧式期权的未来支付函数*/
double payoff(double S) {
    if (S > strike_price) return (S - strike_price);
    else return 0.0;
}

/*离散复制并计算P&L*/
double Replicate(int N) {
    double dt = double(time_span / double(N));
    std::vector<double>path(N + 1,0.0);
    path= brownianBridge(N);//划分为N个区间,生成模拟的股价
    double c_0 = BlackScholesCall(share_price);
    double stock_amount = delta(share_price);
    double money_account = c_0 - share_price * stock_amount;//初始账户额度=卖期权得的-买股票花的
    for (int j = 0; j < N - 1; j++)
    {
        money_account = money_account * exp(risk_free_rate * dt);//账户本身存贷变动
        double stock = path[j + 1];
        double newdelta = delta(stock);
        money_account = money_account - stock * (newdelta - stock_amount);//对冲时股票对账户金额变动影响
        stock_amount = newdelta;
        //cout << money_account;
    }
    money_account = money_account * exp(risk_free_rate * dt);//最后一次金额变动=前一次金额+卖股票的前-期权义务方支付
    money_account = money_account + path[N] * stock_amount - payoff(path[N]);
    //std::cout << money_account << std::endl;
    return money_account;
    
}

/*计算标准差的函数*/
double stddev(const std::vector<double>& v, double mean)
{
    if (v.size() < 2) return 0.0;
    double sum = 0.0;
    for (double x : v) {
        sum += pow(x - mean, 2);
    }
    return sqrt(sum/double(scenarios-1)); // 样本方差使用 scenarios-1 作为除数
}

/*画直方图的函数，可能速度比较慢*/
void draw(const std::vector<double>& v)
{
    std::vector<double> frequency(30,0.0);
    for (int i = 0; i < scenarios; i++)
    {
        if (v[i] > -1.5 && v[i] < 1.5)
        {
            frequency[int(10 * v[i] + 16) - 1] = frequency[int(10 * v[i] + 16) - 1] + 1;
        }
    }
    double all = std::accumulate(frequency.begin(), frequency.end(), 0.0);
    for (int i = 0; i < 30; i++)
    {
        frequency[i] = int(3 * 100 * frequency[i] / all);
        std::cout << "[" << std::fixed << std::setprecision(3) << double(i) / 10.0 - 1.5 << "," << std::fixed << std::setprecision(3) << double(i) / 10.0 - 1.4 << "]:";
        if (i == 14) std::cout << " ";
        if (i > 14)std::cout << "  ";
        std::cout<<" | ";
        for (int j = 0; j < frequency[i]; j++)
        {
            std::cout << "*" ;
        }
        std::cout << " " << std::endl;
    }
    return;
}

int main()
{
    int N;
    std::cin >> N;
    std::cout << "期权公平价格：" << BlackScholesCall(share_price) << std::endl;
    std::vector<double> pal(scenarios,0.0);
    //对N个scenario生成股价曲线并对冲，将结果损益放在一个容器中等待处理。
    double count = 0.0;
    for (int i = 0; i < scenarios; i++) 
    {     
        pal[i] = Replicate(N);
        count += pal[i];
    }
    //下面全是输出的处理
    double mean = count/double(scenarios);
    double std_deviation = stddev(pal, mean);
    //输出直方图
    draw(pal);
    std::cout << std::endl;
    //输出列表
    std::cout << std::setw(8) << " " << " | "
        << std::setw(8) << " " << " | "
        << std::setw(8) << "P&L" << " | "
        << std::setw(8) << "P&L" << " | "
        << std::setw(8) <<  "StDev of P & L as a%"<< " | "<<std::endl;

    std::cout << std::setw(8) << "samples" << " | "
        << std::setw(8) << "trades" << " | "
        << std::setw(8) << "mean" << " | "
        << std::setw(8) << "std.dev." << " | "
        << "of option premiumstd |"<<std::endl;
    std::cout << std::fixed
        << std::setw(8) << scenarios << " | "
        << std::setw(8) << N << " | "
        << std::setw(8) << std::setprecision(3) << mean << " | "
        << std::setw(8) << std::setprecision(2) << std_deviation << " | "
        << std::setw(12) << std::setprecision(2) << 100.0 * std_deviation / BlackScholesCall(share_price) << "         |" ;
    return 0;
}