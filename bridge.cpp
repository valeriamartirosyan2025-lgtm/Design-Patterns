
#include <iostream>
#include <memory>
#include <string>

using namespace std;

class Channel {
public:
    virtual ~Channel() = default;
    virtual void deliver(const string& to, const string& title, const string& body) = 0;
};

class EmailChannel : public Channel {
public:
    void deliver(const string& to, const string& title, const string& body) override {
        cout << "[email to " << to << "] Subject: " << title << "\n    " << body << '\n';
    }
};

class SmsChannel : public Channel {
public:
    void deliver(const string& to, const string& title, const string& body) override {
        string text = title + ": " + body;
        if (text.size() > 40) text = text.substr(0, 37) + "...";
        cout << "[sms to " << to << "] " << text << '\n';
    }
};

class PushChannel : public Channel {
public:
    void deliver(const string& to, const string& title, const string&) override {
        cout << "[push to " << to << "'s phone] " << title << '\n';
    }
};

class Notification {
public:
    explicit Notification(shared_ptr<Channel> channel) : channel_(std::move(channel)) {}
    virtual ~Notification() = default;

    void use_channel(shared_ptr<Channel> channel) { channel_ = std::move(channel); }
    virtual void send(const string& to) = 0;

protected:
    shared_ptr<Channel> channel_;
};

class SecurityAlert : public Notification {
public:
    SecurityAlert(shared_ptr<Channel> channel, string device)
        : Notification(std::move(channel)), device_(std::move(device)) {}

    void send(const string& to) override {
        channel_->deliver(to, "Security alert",
                          "New sign-in from " + device_ + ". Was this you?");
    }

private:
    string device_;
};

class MeetingReminder : public Notification {
public:
    MeetingReminder(shared_ptr<Channel> channel, string topic, int minutes)
        : Notification(std::move(channel)), topic_(std::move(topic)), minutes_(minutes) {}

    void send(const string& to) override {
        channel_->deliver(to, "Reminder",
                          "'" + topic_ + "' starts in " + to_string(minutes_) + " minutes");
    }

private:
    string topic_;
    int minutes_;
};

int main() {
    auto email = make_shared<EmailChannel>();
    auto sms = make_shared<SmsChannel>();
    auto push = make_shared<PushChannel>();

    SecurityAlert alert(email, "Linux laptop");
    MeetingReminder reminder(sms, "Design patterns seminar", 15);

    alert.send("narek@example.com");
    reminder.send("+374 91 000000");

    cout << "--- switching channels at run time\n";
    alert.use_channel(push);
    reminder.use_channel(email);

    alert.send("Narek");
    reminder.send("narek@example.com");
}
