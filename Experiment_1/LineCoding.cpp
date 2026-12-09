// Experiment 1: Line Coding – Unipolar NRZ, Polar NRZ, NRZ-Inverted, Bipolar, Manchester and Differential Manchester Encoding
//
// Problem Statement:
// To write a program in C++ or Java to implement the following line coding techniques:
// a) Unipolar NRZ and Polar NRZ
// b) NRZ-Inverted and Bipolar Encoding
// c) Manchester Encoding and Differential Manchester Encoding.
// File: LineCoding.cpp
//
// BEGINNER NOTES:
// Line coding = converting a string of bits (like 10110) into a voltage signal.
// This program draws the signal as text: a "__" on the "+V" row means the signal is
// high during that bit, a "__" on the "0" row means zero volts, and a "__" on "-V" means negative.
// Each bit is drawn using 2 characters ("__" or two spaces) per bit period
// (Manchester codes use 4 characters = 2 per half-bit).

#include<iostream>   // for cin / cout (keyboard input and screen output)
#include<string>     // for the string type
using namespace std;

// Global variables shared by all functions:
int choice;          // menu option typed by the user (1 to 7)
string inputbin;     // the bit string typed by the user, e.g. "1011001"

// Function declarations (prototypes) so main() can call them below.
void unipolarNRZ();
void polarNRZI();
void polarNRZL();
void bipolar();
void manchester();
void diffmanchester();


// Unipolar NRZ: bit 1 = +V (high), bit 0 = 0V. Only one polarity is used.
void unipolarNRZ(){
    cout<<"Unipolar NRZ: \nInput Bits: "<<inputbin<<endl;

    cout<<"Output Signal: \n";
    // Top row (+V): draw a line wherever the bit is 1.
    cout << "+V |";
    for(char bit : inputbin)
    {
        if(bit == '1')
            cout << "__";
        else
            cout << "  ";
    }
    cout << endl;


    // Bottom row (0V): draw a line wherever the bit is 0.
    cout << "0V |";
    for(char bit : inputbin)
    {
        if(bit == '0')
            cout << "__";
        else
            cout << "  ";
    }
    cout << endl;
};

// Polar NRZ-L (Level): bit 1 = +V, bit 0 = -V. The level itself carries the bit.
void polarNRZL(){

    cout<<"Polar NRZ-L: \nInput Bits: "<<inputbin<<endl;

    cout<<"Output Signal: \n";
    // +V row: line for every 1 bit.
    cout << "+V |";
    for(char bit : inputbin)
    {
        if(bit == '1')
            cout << "__";
        else
            cout << "  ";
    }
    cout << endl;

    // Middle row is just the zero-volt axis, nothing is drawn on it.
    cout << " 0 |"<<endl;

    // -V row: line for every 0 bit.
    cout << "-V |";
    for(char bit : inputbin)
    {
        if(bit == '0')
            cout << "__";
        else
            cout << "  ";
    }
    cout << endl;

}

// Polar NRZ-I (Inverted): a 1 makes the signal FLIP its level, a 0 keeps the level.
// So the information is in the transitions, not in the level itself.
void polarNRZI(){
        cout<<"Polar NRZ-I: \nInput Bits: "<<inputbin<<endl;
        cout<<"Output Signal: \n";

        // level = true means the signal is currently at +V, false means -V. Starts at +V.
        bool level = true;

        // First pass draws the +V row.
        cout << "+V |";
        for(char bit : inputbin){
            if(bit == '0' && level == true) {
                // 0 = no change, we are at +V, so draw the line on this row.
                cout << "__";
            }
            else if(bit == '0' && level == false) {
                // 0 = no change, we are at -V, so nothing on the +V row.
                cout << "  ";
            }
            else if(bit == '1' && level == true) {
                // 1 = flip. The bit is drawn at the flipped level (-V), so blank here; level becomes -V.
                cout << "  ";
                level = false;
            }
            else if(bit == '1' && level == false) {
                // 1 = flip from -V up to +V, so draw the line on this row.
                cout << "__";
                level = true;
            }
    }
    cout << endl;

    // Zero-volt axis (nothing drawn on it).
    cout << " 0 |"<<endl;

    // Second pass draws the -V row with the same rules, starting again at +V.
    level = true;
    cout << "-V |";
       for(char bit : inputbin){
        if(bit == '0' && level == true) {
            cout << "  ";
        }
        else if(bit == '0' && level == false) {
            cout << "__";
        }
        else if(bit == '1' && level == true) {
            cout << "__";
            level = false;
        }
        else if(bit == '1' && level == false) {
            cout << "  ";
            level = true;
        }
    }
    cout << endl;

}

// Bipolar (AMI - Alternate Mark Inversion): 0 = zero volts,
// 1 = alternately +V then -V then +V ... (so consecutive 1s never have the same polarity).
void bipolar(){
    cout<<"Bipolar Encoding: \nInput Bits: "<<inputbin<<endl;
    cout<<"Output Signal: \n";

    // 'positive' remembers whether the NEXT 1 should be drawn at +V (true) or -V (false).
    bool positive = true;

    // +V row: a 1 is drawn here only when it is a "positive" 1.
    cout << "+V |";
    for(char bit : inputbin){
        if(bit == '1'){
            cout << (positive ? "__" : "  ");
            positive = !positive;   // next 1 uses the opposite polarity
        }
        else{
            cout << "  ";
        }
    }
    cout << endl;

    // Zero row: every 0 bit sits at zero volts.
    cout << " 0 |";   // same width as the +V and -V rows, so the three rows line up
        for(char bit : inputbin){
        if(bit == '0'){
            cout << "__";
        }
        else{
            cout << "  ";
        }
    }
    cout<< endl;

    // -V row: a 1 is drawn here when it is a "negative" 1 (same alternation, restarted).
    positive = true;
    cout << "-V |";
    for(char bit : inputbin){
        if(bit == '1'){
            cout << (positive ? "  " : "__");
            positive = !positive;
        }
        else{
            cout << "  ";
        }
    }
    cout << endl;

}

// Manchester: every bit has a transition in the MIDDLE of the bit.
// Here: 1 = high-to-low ("__  " on +V row), 0 = low-to-high.
void manchester(){
    cout<<"Manchester Encoding: \nInput Bits: "<<inputbin<<endl;
    cout<<"Output Signal: \n";

    // +V row: 1 is high in the first half, 0 is high in the second half.
    cout << "+V |";
    for(char bit : inputbin){
        if(bit == '1') cout << "__  ";
        else cout << "  __";
    }
    cout << endl;

    cout << " 0 |" << endl;

    // -V row: the opposite halves of the +V row.
    cout << "-V |";
    for(char bit : inputbin){
        if(bit == '1') cout << "  __";
        else cout << "__  ";
    }
    cout << endl;

}

// Differential Manchester: always a transition in the middle of the bit (gives the clock).
// A 0 ALSO has a transition at the start of the bit; a 1 has none at the start.
void diffmanchester(){
    cout<<"Differential Manchester Encoding: \nInput Bits: "<<inputbin<<endl;
    cout<<"Output Signal: \n";

    bool upperHalf = true; // starting level is +V for the first half-bit

    // +V row.
    cout << "+V |";
    for(char bit : inputbin){
        if(bit == '0') upperHalf = !upperHalf; // 0: transition at the start
        cout << (upperHalf ? "__" : "  ");
        upperHalf = !upperHalf; // always transition in the middle
    }
    cout << endl;

    cout << " 0 |" << endl;

    // -V row: same walk again, drawing where the signal is low.
    upperHalf = true;
    cout << "-V |";
    for(char bit : inputbin){
        if(bit == '0') upperHalf = !upperHalf;
        cout << (upperHalf ? "  " : "__");
        upperHalf = !upperHalf;
    }
    cout << endl;

}


// main(): shows a menu in a loop, reads a choice and a bit string, then calls the matching function.
int main(){

    // Keep repeating until the user enters 7 (Exit).
    while (choice!=7)
    {
    cout<<"\n\t\t**Menu**\n";
    cout<<"1. Unipolar NRZ\n";
    cout<<"2. Polar NRZ-I\n";
    cout<<"3. Polar NRZ-L\n";
    cout<<"4. Bipolar Encoding\n";
    cout<<"5. Manchester Encoding\n";
    cout<<"6. Differential Manchester Encoding\n";
    cout<<"7. Exit\n";

    cout<<"Enter Choice: ";
    // If something that is not a number is typed, stop instead of looping forever.
    if(!(cin>>choice))
        break;

    // Exit right away (no need to ask for bits).
    if(choice==7)
        break;

    cout<<"Enter Binary String: ";
    cin>>inputbin;

    // Pick the technique according to the number typed.
    switch (choice)
    {
    case 1:
        unipolarNRZ();
        break;

    case 2:
        polarNRZI();
        break;

    case 3:
        polarNRZL();
        break;

    case 4:
        bipolar();
        break;

    case 5:
        manchester();
        break;

    case 6:
        diffmanchester();
        break;

    default:
        cout<<"Enter valid choice\n";
        break;

    }
    }
}
