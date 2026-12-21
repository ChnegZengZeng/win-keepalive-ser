#pragma once
#include<iostream>
#include <functional>
#include <tuple>
#include <xutility>
//任务需要返回结果
template<typename MResult = void>
class Task
{
private:
	std::function<MResult()> func_;
public:
	Task() = default;

	template<typename F, typename... Args>
	Task(F&& f, Args&& ... args) {
		//用左边的lambda作用域的f变量名捕获 构造参数f的移动对象
		func_ = [f = std::forward<F>(f), tup = std::make_tuple(std::forward<Args>(args)...)]()mutable -> MResult {
			return std::apply(f, tup);
		};
	}

	MResult execute()const {
		if (!func_) {
			//函数和返回值都是vid
			if constexpr (std::is_void_v<MResult>) {
				return;
			}
			else {
				return MResult{};
			}
		}
		return func_();
	}
	MResult operator()()const { return execute(); }

	class Test {
	public:
		std::string ToString() { Global::g_logger.Write("Test\n"); }
	};

public:
	static void test1(std::string str1, std::string str2) {
		Global::g_logger.Write(std::format("test1 :{},{}", str1, str2));
	}
	static void main() {
		Task tsk1([]() { Global::g_logger.Write("lambda conexpr1"); });
		Task tsk2([](int a, int b) {return a + b; }, 1,2);
		Task tsk3(&Task::test1, "hello", "world");

		Test test;
		Task tsk4(&Test::ToString, &test);

	}
};

