
#include <algorithm>
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

using namespace std;

class StockTicker;

class PriceListener {
public:
    virtual ~PriceListener() = default;
    virtual void on_price_update(StockTicker& ticker, const string& symbol, double price) = 0;
};

class StockTicker {
public:
    void add_listener(PriceListener* listener) {
        lock_guard<mutex> lock(guard_);
        if (find(listeners_.begin(), listeners_.end(), listener) == listeners_.end())
            listeners_.push_back(listener);
    }

    void remove_listener(PriceListener* listener) {
        lock_guard<mutex> lock(guard_);
        listeners_.erase(remove(listeners_.begin(), listeners_.end(), listener),
                         listeners_.end());
    }

    void publish(const string& symbol, double price) {
        cout << "Ticker: " << symbol << " = " << price << '\n';
    
        vector<PriceListener*> recipients;
        {
            lock_guard<mutex> lock(guard_);
            recipients = listeners_;
        }
        for (auto* listener : recipients)
            listener->on_price_update(*this, symbol, price);
    }

private:
    vector<PriceListener*> listeners_;
    mutex guard_;
};

class PortfolioDisplay : public PriceListener {
public:
    void on_price_update(StockTicker&, const string& symbol, double price) override {
        cout << "  [display] " << symbol << " now at $" << price << '\n';
    }
};


class SellOrder : public PriceListener {
public:
    SellOrder(string symbol, double target) : symbol_(std::move(symbol)), target_(target) {}

    void on_price_update(StockTicker& ticker, const string& symbol, double price) override {
        if (symbol != symbol_ || price < target_) return;
        cout << "  [sell order] Sold " << symbol_ << " at $" << price << ", unsubscribing\n";
        ticker.remove_listener(this);
    }

private:
    string symbol_;
    double target_;
};

class DropAlarm : public PriceListener {
public:
    explicit DropAlarm(double percent) : percent_(percent) {}

    void on_price_update(StockTicker&, const string& symbol, double price) override {
        auto& last = last_price_[symbol];
        if (last > 0 && price < last * (1 - percent_ / 100))
            cout << "  [alarm] " << symbol << " dropped more than " << percent_ << "%!\n";
        last = price;
    }

private:
    double percent_;
    map<string, double> last_price_;
};

int main() {
    StockTicker ticker;
    PortfolioDisplay display;
    SellOrder sell("AAPL", 200);
    DropAlarm alarm(5);

    ticker.add_listener(&display);
    ticker.add_listener(&sell);
    ticker.add_listener(&alarm);

    ticker.publish("AAPL", 190);
    ticker.publish("TSLA", 250);
    ticker.publish("AAPL", 205);
    ticker.publish("TSLA", 230);
    ticker.publish("AAPL", 210);

    ticker.remove_listener(&display);
    ticker.publish("AAPL", 180);
}
