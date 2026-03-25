#include <iostream>
#include "queue.hpp"

int main()
{
	queue<int, 5> q{ 1, 2, 3, 4, 5 };
	while (!q.empty())
		std::cout << q.pop();
}
