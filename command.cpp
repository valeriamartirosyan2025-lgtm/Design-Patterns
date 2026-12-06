
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;


class Lamp {
public:
    explicit Lamp(string room) : room_(std::move(room)) {}
    void set_on(bool on) {
        on_ = on;
        cout << "  " << room_ << " lamp " << (on ? "ON" : "OFF") << '\n';
    }
    bool is_on() const { return on_; }

private:
    string room_;
    bool on_ = false;
};

class Heater {
public:
    void set_temperature(int t) {
        temperature_ = t;
        cout << "  Heater set to " << t << " C\n";
    }
    int temperature() const { return temperature_; }

private:
    int temperature_ = 20;
};

class Action {
public:
    virtual ~Action() = default;
    virtual void run() = 0;
    virtual void revert() = 0;
    virtual string describe() const = 0;
};

class SwitchLamp : public Action {
public:
    SwitchLamp(Lamp& lamp, bool on) : lamp_(lamp), on_(on) {}
    void run() override { was_on_ = lamp_.is_on(); lamp_.set_on(on_); }
    void revert() override { lamp_.set_on(was_on_); }
    string describe() const override { return on_ ? "lamp on" : "lamp off"; }

private:
    Lamp& lamp_;
    bool on_;
    bool was_on_ = false;
};

class ChangeTemperature : public Action {
public:
    ChangeTemperature(Heater& heater, int t) : heater_(heater), target_(t) {}
    void run() override { previous_ = heater_.temperature(); heater_.set_temperature(target_); }
    void revert() override { heater_.set_temperature(previous_); }
    string describe() const override { return "heater " + to_string(target_) + " C"; }

private:
    Heater& heater_;
    int target_;
    int previous_ = 0;
};


class Scene : public Action {
public:
    explicit Scene(string name) : name_(std::move(name)) {}
    Scene& add(unique_ptr<Action> a) { steps_.push_back(std::move(a)); return *this; }

    void run() override {
        for (auto& s : steps_) s->run();
    }
    void revert() override {
        for (auto it = steps_.rbegin(); it != steps_.rend(); ++it) (*it)->revert();
    }
    string describe() const override { return "scene '" + name_ + "'"; }

private:
    string name_;
    vector<unique_ptr<Action>> steps_;
};

class Hub {
public:
    void schedule(unique_ptr<Action> a) { pending_.push_back(std::move(a)); }

    void run_pending() {
        for (auto& a : pending_) {
            cout << "Hub runs: " << a->describe() << '\n';
            a->run();
            done_.push_back(std::move(a));
        }
        pending_.clear();
    }

    void revert_last() {
        if (done_.empty()) {
            cout << "Hub: nothing to revert\n";
            return;
        }
        cout << "Hub reverts: " << done_.back()->describe() << '\n';
        done_.back()->revert();
        done_.pop_back();
    }

private:
    vector<unique_ptr<Action>> pending_;
    vector<unique_ptr<Action>> done_;
};

int main() {
    Lamp kitchen("Kitchen"), bedroom("Bedroom");
    Heater heater;
    Hub hub;

    hub.schedule(make_unique<SwitchLamp>(kitchen, true));
    hub.schedule(make_unique<ChangeTemperature>(heater, 23));

    auto night = make_unique<Scene>("good night");
    night->add(make_unique<SwitchLamp>(kitchen, false))
          .add(make_unique<SwitchLamp>(bedroom, false))
          .add(make_unique<ChangeTemperature>(heater, 18));
    hub.schedule(std::move(night));

    hub.run_pending();

    hub.revert_last();
    hub.revert_last();
    hub.revert_last();
    hub.revert_last();
}
