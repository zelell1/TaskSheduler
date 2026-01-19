#include "scheduler.h" 

#include <gtest/gtest.h>

float func(const float& a, const float& b, const float& c) {
    return a * b - c + 249;
};


struct functor {
    const float operator()(const float& a) {
        return a + 8.0f;
    }
};



struct TestClass {
    float value;
    
    TestClass(float v) : value(v) {}
    
    float multiply(float x) const {
        return value * x;
    }
    
    float add(float x) {
        return value += x;
    }
};

TEST(CallableObjectsTests, Lambda) {
    TTaskScheduler scheduler;
    float a = 1;
    float c = 0;
    auto id1 = scheduler.add([](float a, float c) {return -4 * a * c;}, a, c);
    EXPECT_EQ(scheduler.getResult<float>(id1), 0);
}

TEST(CallableObjectsTests, Functor) {
    TTaskScheduler scheduler;
    struct functor {
        const float operator()(const float& a) {
            return a + 8.0f;
        }
    };
    
    float a = 1;
    float c = 0;
    auto id1 = scheduler.add([](float a, float c) {return -4 * a * c;}, a, c);
    auto id2 = scheduler.add(functor(), scheduler.getFutureResult<float>(id1));
    EXPECT_EQ(scheduler.getResult<float>(id2), 8.0f);
}

TEST(CallableObjectsTests, Function) {
    TTaskScheduler scheduler;
    float a = 1;
    float b = -2;
    float c = 0;
    auto id1 = scheduler.add([](float a, float c) {return -4 * a * c;}, a, c);
    auto id2 = scheduler.add(functor(), scheduler.getFutureResult<float>(id1));
    auto id3 = scheduler.add(func, a, b, scheduler.getFutureResult<float>(id2));
    EXPECT_EQ(scheduler.getResult<float>(id3), 239);

}

TEST(CallableObjectsTests, ConstMemberFunction) {
    TTaskScheduler scheduler;
    TestClass obj(5.0f);
    float x = 3.0f;
    
    auto id1 = scheduler.add(&TestClass::multiply, obj, x);
    EXPECT_EQ(scheduler.getResult<float>(id1), 15.0f);
}

TEST(CallableObjectsTests, NonConstMemberFunction) {
    TTaskScheduler scheduler;
    TestClass obj(5.0f);
    float x = 3.0f;
    
    auto id1 = scheduler.add(&TestClass::add, &obj, x);
    EXPECT_EQ(scheduler.getResult<float>(id1), 8.0f);
    EXPECT_EQ(obj.value, 8.0f);
    
    auto id2 = scheduler.add(&TestClass::add, &obj, 2.0f);
    EXPECT_EQ(scheduler.getResult<float>(id2), 10.0f);
    EXPECT_EQ(obj.value, 10.0f);
}

TEST(CallableObjectsTests, MemberField) {
    TTaskScheduler scheduler;
    TestClass obj(7.5f);
    
    auto id1 = scheduler.add(&TestClass::value, obj);
    EXPECT_EQ(scheduler.getResult<float>(id1), 7.5f);

    auto id2 = scheduler.add(&TestClass::value, &obj);
    scheduler.getResult<float&>(id2) = 10.0f;
    EXPECT_EQ(scheduler.getResult<float&>(id2) , 10.0f);
}

TEST(CallableObjectsTests, DifferentOperations) {
    TTaskScheduler scheduler;
    TestClass obj(2.0f);
    
    auto id1 = scheduler.add(&TestClass::multiply, obj, 3.0f);
    auto id2 = scheduler.add(functor(), scheduler.getFutureResult<float>(id1));
    auto id3 = scheduler.add([](float a, float b) { return a + b; }, 
                           scheduler.getFutureResult<float>(id2), 4.0f);
    
    EXPECT_EQ(scheduler.getResult<float>(id3), 18.0f); 
}
