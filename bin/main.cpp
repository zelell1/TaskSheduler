#include <iostream>

#include "scheduler.h"
#include "is_same.h"
#include <optional>

struct AddNumber {
    float add(float a) const {
        return a + number;
    }

    float number;
};
// int main() {
//         float x = 3.0;
//         float y = 4.0;

//         TTaskScheduler scheduler;

//         auto id1 = scheduler.add([](float v) { return v * v; }, x);  // x^2
//         auto id2 = scheduler.add([](float v) { return v * v; }, y);  // y^2
//         auto id3 = scheduler.add([](float a, float b) { return a + b; },
//                                 scheduler.getFutureResult<float>(id1),
//                                 scheduler.getFutureResult<float>(id2)); // x^2 + y^2
//         auto id4 = scheduler.add([](float sum) { return std::sqrt(sum); },
//                                 scheduler.getFutureResult<float>(id3)); // sqrt(x^2 + y^2)

        
//    std::cout << scheduler.getResult<float&>(id4);
//     return 0;
// }


int main(int argc, char** argv) {
    // std::cout << 1;
    float a = 1;
    float b = -2;
    float c = 0;
    AddNumber add{
        .number = 3
    };

    TTaskScheduler scheduler;
    auto id1 = scheduler.add([](float a, float c) {return -4 * a * c;}, a, c);

    auto id2 = scheduler.add([](float b, float v) {return b * b + v;}, b, scheduler.getFutureResult<float>(id1));

    auto id3 = scheduler.add([](float b, float d) {return -b + std::sqrt(d);}, b, scheduler.getFutureResult<float>(id2));

    auto id4 = scheduler.add([](float b, float d) {return -b - std::sqrt(d);}, b, scheduler.getFutureResult<float>(id2));

    auto id5 = scheduler.add([](float a, float v) {return v / (2 * a);}, a, scheduler.getFutureResult<float>(id3));

    auto id6 = scheduler.add([](float a, float v) {return v / (2 * a);}, a, scheduler.getFutureResult<float>(id4));

    auto id7 = scheduler.add(&AddNumber::add, add, scheduler.getFutureResult<float>(id6));

    scheduler.executeAll();

    std::cout << "x1 = " << scheduler.getResult<float>(id5) << std::endl;
    std::cout << "x2 = " << scheduler.getResult<float>(id6) << std::endl;
    std::cout << "x3 = " << scheduler.getResult<float>(id7) << std::endl;
    return 0;
}
