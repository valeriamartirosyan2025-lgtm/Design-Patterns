
#include <iostream>
#include <memory>
#include <string>

using namespace std;

struct Patient {
    string name;
    int severity;  
};

class MedicalStaff {
public:
    virtual ~MedicalStaff() = default;

    MedicalStaff* then(unique_ptr<MedicalStaff> next) {
        next_ = std::move(next);
        return next_.get();
    }

    void treat(const Patient& p) {
        if (can_treat(p)) {
            cout << "  " << title() << " treats " << p.name << '\n';
        } else if (next_) {
            cout << "  " << title() << " refers " << p.name << " onward\n";
            next_->treat(p);
        } else {
            cout << "  Nobody here can treat " << p.name << " - transfer to another hospital\n";
        }
    }

protected:
    virtual bool can_treat(const Patient& p) const = 0;
    virtual string title() const = 0;

private:
    unique_ptr<MedicalStaff> next_;
};

class Nurse : public MedicalStaff {
protected:
    bool can_treat(const Patient& p) const override { return p.severity <= 3; }
    string title() const override { return "Nurse"; }
};

class Physician : public MedicalStaff {
protected:
    bool can_treat(const Patient& p) const override { return p.severity <= 6; }
    string title() const override { return "Physician"; }
};

class Surgeon : public MedicalStaff {
protected:
    bool can_treat(const Patient& p) const override { return p.severity <= 9; }
    string title() const override { return "Surgeon"; }
};

int main() {
    auto reception = make_unique<Nurse>();
    reception->then(make_unique<Physician>())
             ->then(make_unique<Surgeon>());

    for (const Patient& p : {Patient{"Anna", 2}, Patient{"Davit", 5},
                             Patient{"Lilit", 8}, Patient{"Aram", 10}}) {
        cout << p.name << " (severity " << p.severity << ")\n";
        reception->treat(p);
    }
}
