#include <iostream>
#include "scheduler.h"
struct AddNumber {
    float add(float a) const {
        return a + number;
    }

    float number;
};
double s(float a, float b, float q) {
    std::cout << a << " " << b << " " << q << '\n';
    return a + b + q;
}

int main(int argc, char** argv) {
    // std::cout << 1;
    float a = 13.0f;
    float b = 2.0f;
    float c = 0;
    // AddNumber add{
    //     .number = 3
    // };

    TTaskScheduler scheduler;
    arg_handler<float, float, float> k(a, b, c);
    std::cout << call(s, k);
    // auto id1 = scheduler.add([](float a, float c) {return -4 * a * c;}, a, c);

    // auto id2 = scheduler.add([](float b, float v) {return b * b + v;}, b, scheduler.getFutureResult<float>(id1));

    // auto id3 = scheduler.add([](float b, float d) {return -b + std::sqrt(d);}, b, scheduler.getFutureResult<float>(id2));

    // auto id4 = scheduler.add([](float b, float d) {return -b - std::sqrt(d);}, b, scheduler.getFutureResult<float>(id2));

    // auto id5 = scheduler.add([](float a, float v) {return v / (2 * a);}, a, scheduler.getFutureResult<float>(id3));

    // auto id6 = scheduler.add([](float a, float v) {return v / (2 * a);}, a, scheduler.getFutureResult<float>(id4));

    // auto id7 = scheduler.add(&AddNumber::add, add, scheduler.getFutureResult<float>(id6));

    // scheduler.executeAll();

    // std::cout << "x1 = " << scheduler.getResult<float>(id5) << std::endl;
    // std::cout << "x2 = " << scheduler.getResult<float>(id6) << std::endl;
    // std::cout << "x3 = " << scheduler.getResult<float>(id7) << std::endl;
    return 0;
}
