#include <iostream>
#include <string>
#include <vector>

void print_signal(const std::string& name, const std::vector<int>& levels) {
    std::cout << name << ":\n  Levels: ";
    for (int v : levels) std::cout << (v > 0 ? "+1 " : (v < 0 ? "-1 " : " 0 "));
    std::cout << "\n  Wave  : ";
    for (int v : levels) std::cout << (v > 0 ? "|‾‾|" : (v < 0 ? "|__|" : "----"));
    std::cout << "\n\n";
}

int main() {
    std::string bits;
    std::cout << "Enter binary data (e.g. 1011001): ";
    std::cin >> bits;

    std::vector<int> unipolar, polar_nrz, nrzi, bipolar, manchester, diff_manchester;
    int last_nrzi = -1;
    int last_ami = -1;
    int last_dm = 1; // Level before bit start

    for (char c : bits) {
        int b = c - '0';

        // 1. Unipolar NRZ: 1 -> +1, 0 -> 0
        unipolar.push_back(b == 1 ? 1 : 0);

        // 2. Polar NRZ (NRZ-L): 1 -> +1, 0 -> -1
        polar_nrz.push_back(b == 1 ? 1 : -1);

        // 3. NRZ Inverted (NRZ-I): 1 -> invert, 0 -> no change
        if (b == 1) last_nrzi = -last_nrzi;
        nrzi.push_back(last_nrzi);

        // 4. Bipolar AMI: 0 -> 0, 1 -> alternating +1 / -1
        if (b == 0) {
            bipolar.push_back(0);
        } else {
            last_ami = -last_ami;
            bipolar.push_back(last_ami);
        }

        // 5. Manchester (IEEE 802.3): 0 -> (+1, -1), 1 -> (-1, +1)
        if (b == 0) {
            manchester.push_back(1);
            manchester.push_back(-1);
        } else {
            manchester.push_back(-1);
            manchester.push_back(1);
        }

        // 6. Differential Manchester: 0 -> transition at start, 1 -> no transition at start; always mid-bit transition
        if (b == 0) last_dm = -last_dm;
        diff_manchester.push_back(last_dm);
        last_dm = -last_dm;
        diff_manchester.push_back(last_dm);
    }

    std::cout << "\n--- Line Coding Waveforms ---\n";
    print_signal("1. Unipolar NRZ", unipolar);
    print_signal("2. Polar NRZ (NRZ-L)", polar_nrz);
    print_signal("3. NRZ Inverted (NRZ-I)", nrzi);
    print_signal("4. Bipolar (AMI)", bipolar);
    print_signal("5. Manchester (2 halves/bit)", manchester);
    print_signal("6. Differential Manchester (2 halves/bit)", diff_manchester);
    return 0;
}
