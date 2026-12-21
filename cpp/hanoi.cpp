#include <iostream>

using namespace std;

enum Hanoi {FIRST=1, SECOND=2, THIRD=3};

void _han(int from, int to, int temp, int n) {
    if(n == 1) {
        cout<<from<<"->"<<to<<endl;
        return;
    }
    _han(from, temp, to, n-1);
    _han(from, to, temp, 1);
    _han(temp, to, from, n-1);
}
/*

*/

void han(int n) {
    _han(FIRST, THIRD, SECOND, n);
}


int main() {

    int n;
    cin>>n;


    han(n);
    return 0;
}