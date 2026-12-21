#include <iostream>

using namespace std;



template <typename T> 
T max_three(T a, T b, T c) {
    T m;
    if(a> b && a>c) return a;
    if(b > a && b>c ) return b;
    if(c > a && c>b) return c;
    return a;
}


int main() {
    int a(1), b(2), c(4);
    double ax(1.4), bx(2.3), cx(1.2);
    auto x = max_three(a, b, c);
    cout<<x<<endl;

    auto y = max_three(ax, bx, cx);
    cout<<y<<endl;


    return 0;
}