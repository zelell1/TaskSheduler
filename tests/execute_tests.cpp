#include "scheduler.h" 

#include <gtest/gtest.h>
#include <numeric>

struct AddNumber {
    float add(float a) const {
        return a + number;
    }

    float number;
};

void foo(int& x, int& y, int& z) {
    ++x;
    ++y; 
    z += x + y;
    return;
}

struct CopyCounter {
    static int copies;
    int v;
    CopyCounter(int v):v(v){}
    CopyCounter(const CopyCounter& other) :v(other.v){ ++copies; }
    CopyCounter(CopyCounter&& other):v(other.v){}
    CopyCounter& operator=(const CopyCounter&)=default;
    CopyCounter& operator=(CopyCounter&&)=default;
    int get() const { return v; }
};
int CopyCounter::copies = 0;

struct Calculator {
    struct Storage {
        int number = 10;
    } storage;

    int& AccessValue() {
        return storage.number;
    }
};


TEST(TaskShedulerTestSuit, ReferenceTest) {
    TTaskScheduler scheduler;
    Calculator calc;

    auto task1 = scheduler.add(&Calculator::AccessValue, &calc);
    auto task2 = scheduler.add(
        [](int& ref) { ref += 15; return ref; },
        scheduler.getFutureResult<int&>(task1)
    );

    ASSERT_EQ(scheduler.getResult<int&>(task2), 25);
}


TEST(TaskShedulerTestSuit, MainTest) {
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
    EXPECT_EQ(scheduler.getResult<float>(id5), 2);
    EXPECT_EQ(scheduler.getResult<float>(id6), 0);
    EXPECT_EQ(scheduler.getResult<float>(id7), 3);
}

TEST(TaskShedulerTestSuit, TwoGetFutureResult) {
    float x = 3.0;
    float y = 4.0;
    TTaskScheduler scheduler;
    auto id1 = scheduler.add([](float v) { return v * v; }, x);
    auto id2 = scheduler.add([](float v) { return v * v; }, y); 
    auto id3 = scheduler.add([](float a, float b) { return a + b; }, scheduler.getFutureResult<float>(id1), 
    scheduler.getFutureResult<float>(id2));
    auto id4 = scheduler.add([](float sum) { return std::sqrt(sum); }, scheduler.getFutureResult<float>(id3));
    EXPECT_EQ(scheduler.getResult<float>(id4), 5);
}

TEST(TaskShedulerTestSuit, VoidFunctions) {
    int x = 3;
    int y = 4;
    int z = 4;
    TTaskScheduler scheduler;
    auto id1 = scheduler.add(foo, x, y, z);
    scheduler.executeAll();
    EXPECT_EQ(x, 4);
    EXPECT_EQ(y, 5);
    EXPECT_EQ(z, 13);
}

TEST(TaskShedulerTestSuit, FunctionCallCount) {
    TTaskScheduler scheduler;
    int call_count = 0;
    auto id = scheduler.add([&call_count]() {
        ++call_count;
        return 42;
    });

    EXPECT_EQ(call_count, 0);

    int result1 = scheduler.getResult<int>(id);
    EXPECT_EQ(result1, 42);
    EXPECT_EQ(call_count, 1);

    int result2 = scheduler.getResult<int>(id);
    EXPECT_EQ(result2, 42);
    EXPECT_EQ(call_count, 1);
}


TEST(TaskShedulerTestSuit, DependentTaskCallCount) {
    TTaskScheduler scheduler;
    int provider_calls = 0;

    auto id1 = scheduler.add([&provider_calls]() {
        ++provider_calls;
        return 5;
    });

    auto id2 = scheduler.add([](int x) {return x * 3;}, scheduler.getFutureResult<int>(id1));
    EXPECT_EQ(provider_calls, 0);

    int task2 = scheduler.getResult<int>(id2);
    EXPECT_EQ(task2, 15);
    EXPECT_EQ(provider_calls, 1);

    int task2_b = scheduler.getResult<int>(id2);
    EXPECT_EQ(task2_b, 15);
    EXPECT_EQ(provider_calls, 1);

    int task1 = scheduler.getResult<int>(id1);
    EXPECT_EQ(task1, 5);
    EXPECT_EQ(provider_calls, 1);
}

TEST(TaskShedulerTestSuit, RvalueReferenceTest) {
    TTaskScheduler scheduler;
    auto id = scheduler.add([](std::string&& str) { return str.size(); }, std::string("temporary string"));
    EXPECT_EQ(scheduler.getResult<std::size_t>(id), 16);
}

TEST(TaskShedulerTestSuit, IndependentParallelTasks) {
    TTaskScheduler scheduler;
    std::atomic<int> counter{0};
    for (int i = 0; i < 10; ++i) {
        scheduler.add([&counter] { counter++; });
    }
    scheduler.executeAll();
    EXPECT_EQ(counter, 10);
}

TEST(TaskShedulerTestSuit, STLContainers) {
    TTaskScheduler scheduler;
    std::vector<int> data{1, 2, 3};
    
    auto process = scheduler.add([](std::vector<int> v) {v.push_back(4); return v;}, data);
    
    auto sum = scheduler.add([](const std::vector<int>& v) {return std::accumulate(v.begin(), v.end(), 0);}, 
    scheduler.getFutureResult<std::vector<int>>(process));
    
    scheduler.executeAll();
    
    auto res_vec = scheduler.getResult<std::vector<int>>(process);
    EXPECT_EQ(res_vec.size(), 4);
    EXPECT_EQ(scheduler.getResult<int>(sum), 10);
}

TEST(TaskShedulerTestSuit, CustomTypes) {
    struct CustomType {
        int id;
        std::string name;
        
        CustomType process() const {
            return {id * 2, name + "_processed"};
        }
    };

    TTaskScheduler scheduler;
    CustomType input{10, "test"};
    
    auto task = scheduler.add(&CustomType::process, input);
    scheduler.executeAll();
    
    auto result = scheduler.getResult<CustomType>(task);
    EXPECT_EQ(result.id, 20);
    EXPECT_EQ(result.name, "test_processed");
}

TEST(TaskShedulerTestSuit, DataTransformationChain) {
    TTaskScheduler scheduler;
    
    auto task1 = scheduler.add([] { return std::string("hello"); });
    auto task2 = scheduler.add([](std::string s) { std::transform(s.begin(), s.end(), s.begin(), ::toupper); return s;},
     scheduler.getFutureResult<std::string>(task1));
    auto task3 = scheduler.add([](std::string s) { return s + " WORLD"; }, scheduler.getFutureResult<std::string>(task2));
    scheduler.executeAll();
    EXPECT_EQ(scheduler.getResult<std::string>(task3), "HELLO WORLD");
}

TEST(TaskShedulerTestSuit, TaskThrowsException) {
    TTaskScheduler scheduler;
    auto throwing_task = scheduler.add([]() -> int {
        throw std::runtime_error("Task failed!");
    });
    EXPECT_THROW(scheduler.executeAll(), std::runtime_error);
}

TEST(TaskShedulerTestSuit, LambdaWithCapturedState) {
    TTaskScheduler scheduler;
    int x = 10;
    int y = 20;
    auto sum_task = scheduler.add([x, y]() { return x + y; });
    scheduler.executeAll();
    auto result = scheduler.getResult<int>(sum_task);
    EXPECT_EQ(result, 30);
}

TEST(TaskShedulerTestSuit, InvariantExecuteAllTest) {
    TTaskScheduler scheduler;
    size_t counter = 0;

    auto id0 = scheduler.add([&counter](int a, int b) {counter++; return a * b - a + b;},2, 3);
    auto id1 = scheduler.add([](int a){return a * 2;}, scheduler.getResult<int>(id0));
    auto id2 = scheduler.add([](int a){return a * 3;}, scheduler.getResult<int>(id0));

    scheduler.executeAll();

    EXPECT_EQ(counter, 1);
    EXPECT_EQ(scheduler.getResult<int>(id1), 14);
    EXPECT_EQ(scheduler.getResult<int>(id2), 21);

}

TEST(TaskShedulerTestSuit, SequenceSchedulerAllTest) {
    TTaskScheduler scheduler;

    size_t counter_1 = 0;
    size_t counter_2 = 0;
    size_t counter_3 = 0;
    size_t counter_4 = 0;


    auto id1 = scheduler.add([&counter_1](){++counter_1; return 4;});
    auto id2 = scheduler.add([&counter_2](int a){++counter_2; return a + 1;}, scheduler.getFutureResult<int>(id1));
    auto id3 = scheduler.add([&counter_3](int a){++counter_3; return a + 2;}, scheduler.getFutureResult<int>(id2));
    auto id4 = scheduler.add([&counter_4](int a, int b){++counter_4; return a + b;}, 
    scheduler.getFutureResult<int>(id2), scheduler.getFutureResult<int>(id3));

    scheduler.executeAll();

    EXPECT_EQ(counter_1, 1);
    EXPECT_EQ(counter_2, 1);
    EXPECT_EQ(counter_3, 1);
    EXPECT_EQ(counter_4, 1);

    int i1 = scheduler.getResult<int>(id1);
    int i2 = scheduler.getResult<int>(id2);
    int i3 = scheduler.getResult<int>(id3);
    int i4 = scheduler.getResult<int>(id4);

    EXPECT_EQ(i1, 4);
    EXPECT_EQ(i2, 5);
    EXPECT_EQ(i3, 7);
    EXPECT_EQ(i4, 12);
}

TEST(TaskShedulerTestSuit, OptionalReferenceWrapper) {
    TTaskScheduler scheduler;
    int x = 5;
    auto id = scheduler.add([](std::optional<std::reference_wrapper<int>> wrap){
        if(wrap) wrap->get() += 10;
        return wrap ? wrap->get() : -1;
    }, std::optional<std::reference_wrapper<int>>(std::ref(x)));
    EXPECT_EQ(scheduler.getResult<int>(id), 15);
    EXPECT_EQ(x, 15);
}

TEST(TaskShedulerTestSuit, NoUnnecessaryCopies) {
    TTaskScheduler scheduler;
    CopyCounter::copies = 0;
    CopyCounter obj(7);
    auto id = scheduler.add([](const CopyCounter& c){ return c.get() * 2;}, obj);
    scheduler.executeAll();
    EXPECT_EQ(scheduler.getResult<int>(id), 14);
    EXPECT_EQ(CopyCounter::copies, 0);
}

TEST(TaskShedulerTestSuit, ComplexPartialExecution) {
    TTaskScheduler scheduler;

    bool is_task0 = false; 
    bool is_task1 = false;
    bool is_task2 = false;
    bool is_task3 = false;
    bool is_task4 = false; 
    bool is_task5 = false;

    auto id0 = scheduler.add([&] {is_task0 = true; return 10;});
    auto id1 = scheduler.add([&](int a) { is_task1 = true; return a + 1;}, scheduler.getFutureResult<int>(id0));
    auto id2 = scheduler.add([&] {is_task2 = true; return 5;});
    auto id3 = scheduler.add([&](int b, int c) {is_task3 = true; return b * c;}, scheduler.getFutureResult<int>(id1),
    scheduler.getFutureResult<int>(id2));
    auto id4 = scheduler.add([&](int d) {is_task4 = true; return d - 5;}, scheduler.getFutureResult<int>(id3));
    auto id5 = scheduler.add([&] {is_task5 = true; return 100;});

    EXPECT_FALSE(is_task0);
    EXPECT_FALSE(is_task1);
    EXPECT_FALSE(is_task2);
    EXPECT_FALSE(is_task3);
    EXPECT_FALSE(is_task4);
    EXPECT_FALSE(is_task5);

    int res3 = scheduler.getResult<int>(id3);
    EXPECT_TRUE(is_task0);
    EXPECT_TRUE(is_task1);
    EXPECT_TRUE(is_task2);
    EXPECT_TRUE(is_task3);
    EXPECT_FALSE(is_task4);
    EXPECT_FALSE(is_task5);
    EXPECT_EQ(res3, 55);

    is_task0 = is_task1 = is_task2 = is_task3 = false;
    int res3b = scheduler.getResult<int>(id3);
    EXPECT_FALSE(is_task0);
    EXPECT_FALSE(is_task1);
    EXPECT_FALSE(is_task2);
    EXPECT_FALSE(is_task3);
    EXPECT_EQ(res3b, 55);

    int res4 = scheduler.getResult<int>(id4);
    EXPECT_FALSE(is_task0);
    EXPECT_FALSE(is_task1);
    EXPECT_FALSE(is_task2);
    EXPECT_FALSE(is_task3);
    EXPECT_TRUE(is_task4);
    EXPECT_EQ(res4, 50);

    int res5 = scheduler.getResult<int>(id5);
    EXPECT_TRUE(is_task5);
    EXPECT_EQ(res5, 100);
}

TEST(TaskShedulerTestSuit, InvalidIdThrows) {
    TTaskScheduler scheduler;
    EXPECT_THROW(scheduler.getResult<int>(239), std::out_of_range);
}

TEST(TaskSchedulerTestSuit, AddWithInvalidFutureThrows) {
    TTaskScheduler scheduler;
    size_t invalidId = 5;
    EXPECT_THROW({ scheduler.add([](int x) { return x * 2; }, scheduler.getFutureResult<int>(invalidId));}, std::out_of_range);
}

TEST(TaskShedulerTestSuit, CastTest) {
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
   
    EXPECT_EQ(scheduler.getResult<float&>(id5), 2);
    EXPECT_EQ(scheduler.getResult<const float&>(id5), 2);
    EXPECT_EQ(scheduler.getResult<const float>(id5), 2);
    EXPECT_EQ(scheduler.getResult<float>(id6), 0);
    EXPECT_EQ(scheduler.getResult<float>(id7), 3);
    EXPECT_THROW(scheduler.getResult<int>(id7), std::bad_cast);
    EXPECT_THROW(scheduler.getResult<std::string>(id7), std::bad_cast);
}

TEST(TaskShedulerTestSuit, ComplexVoidInteraction) {
    float a = 2;
    float b = -4;
    float c = 1;

    struct Context {
        float mult = 1;
        float bias = 0;
        void applyMult(float x) { mult = x; }
        void applyBias(float x) { bias = x; }
        float process(float x) const { return x * mult + bias; }
    };

    AddNumber adder{ .number = 10 };
    Context ctx;

    TTaskScheduler scheduler;

    auto id1 = scheduler.add([](float a, float c) {return -4 * a * c;}, a, c);
    auto id2 = scheduler.add([](float b, float v) { return b * b + v;}, b, scheduler.getFutureResult<float>(id1));
    auto id3 = scheduler.add([](float x) { return std::sqrt(x);}, scheduler.getFutureResult<float>(id2));
    auto id4 = scheduler.add(&Context::applyMult, ctx, scheduler.getFutureResult<float>(id3));
    auto id5 = scheduler.add(&Context::applyBias, ctx, 5.0f);
    auto id6 = scheduler.add([](float a, float b) { return a + b; }, a, b);

    auto id7 = scheduler.add([&](float x) {return ctx.process(x);}, scheduler.getFutureResult<float>(id6));

    auto id8 = scheduler.add(&AddNumber::add, adder, scheduler.getFutureResult<float>(id7));

    scheduler.executeAll();
    float raw = a + b;           
    float sqrt_val = std::sqrt(8.0f);  
    float expected = raw * sqrt_val + 5;  
    float final_expected = expected + 10; 
    EXPECT_EQ(scheduler.getResult<float>(id8), final_expected);
}


TEST(TaskShedulerTestSuit, MultipleDependenciesTest) {
    struct State {
        int x = 1;
        int y = 2;
        void addX() { ++x; }
        void mulY() { y *= 2; }
        int get() const { return x + y; }
    };

    struct Processor {
        int add(int a, int b) const { return a + b; }
        float div(float a, float b) const {
            if (b == 0.0f) throw std::runtime_error("division by zero");
            return a / b;
        }
    };

    State state;
    Processor proc;

    TTaskScheduler scheduler;

    auto id1 = scheduler.add([] { return 10; });  
    auto id2 = scheduler.add([] { return 20; });     
    auto id3 = scheduler.add([] { return 30; });
    auto id4 = scheduler.add([] { return 40; });
    auto id5 = scheduler.add([](int a, int b, int c) { return a + b + c; }, scheduler.getFutureResult<int>(id1), 
    scheduler.getFutureResult<int>(id2), scheduler.getFutureResult<int>(id3));
    auto id6 = scheduler.add([](int a, int b) { return a * b; }, scheduler.getFutureResult<int>(id2), scheduler.getFutureResult<int>(id4));
    auto id7 = scheduler.add([](int a, int b) { return a + b; }, scheduler.getFutureResult<int>(id5), scheduler.getFutureResult<int>(id6));
    auto id8 = scheduler.add(&State::addX, state);           
    auto id9 = scheduler.add(&State::mulY, state);      
    auto id10 = scheduler.add([&] { return state.get(); });  
    auto id11 = scheduler.add([](int a, int b) { return a + b; }, scheduler.getFutureResult<int>(id7), scheduler.getFutureResult<int>(id10));
    auto id12 = scheduler.add([](float a, float b) { return a / b; }, 100.0f, scheduler.getFutureResult<int>(id11));
    auto id13 = scheduler.add([](int a, int b, int c) { return a + b - c; }, scheduler.getFutureResult<int>(id5), 
    scheduler.getFutureResult<int>(id6), scheduler.getFutureResult<int>(id7));

    scheduler.executeAll();

    EXPECT_EQ(scheduler.getResult<int>(id5), 60);
    EXPECT_EQ(scheduler.getResult<int>(id6), 800);
    EXPECT_EQ(scheduler.getResult<int>(id7), 860);
    EXPECT_EQ(scheduler.getResult<int>(id10), 6);
    EXPECT_EQ(scheduler.getResult<int>(id11), 866);
    EXPECT_NEAR(scheduler.getResult<float>(id12), 0.115473f, 1e-6);
    EXPECT_EQ(scheduler.getResult<int>(id13), 0); 
    EXPECT_EQ(state.x, 2); 
    EXPECT_EQ(state.y, 4);  
}
