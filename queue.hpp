#pragma once

#include <stdexcept>
#include <initializer_list>
#include <utility>
#include <type_traits>
#include <new>
#include <cstddef>

template <typename ValueType, std::size_t Capacity>
	requires ((Capacity > 0) 
			&& (std::is_copy_constructible_v<ValueType> || std::is_move_constructible_v<ValueType>))
class queue
{
public:

	// CONSTRUCTORS & STUFF

	queue()
		: m_size(0), m_readIndex(0), m_writeIndex(0)
	{
	}

	queue(std::initializer_list<ValueType> data)
		: queue{}
	{
		for (const ValueType& value : data)
			push(value);
	}

	queue(const queue<ValueType, Capacity>& other)
		: queue{}
	{
		const ValueType* data = std::launder(reinterpret_cast<const ValueType*>(other.m_bytes));
		
		for (std::size_t i = 0; i < other.m_size; ++i)
			emplace(data[(other.m_readIndex + i) % Capacity]);
	}

	queue(queue<ValueType, Capacity>&& other)
		: queue{}
	{
		ValueType* data = std::launder(reinterpret_cast<ValueType*>(other.m_bytes));

		for (std::size_t i = 0; i < other.m_size; ++i)
			emplace(std::move(data[(other.m_readIndex + i) % Capacity]));
		
		other.clear();
	}

	auto& operator=(const queue<ValueType, Capacity>& other)
	{
		if (this != &other)
		{
			clear();

			const ValueType* data = std::launder(reinterpret_cast<const ValueType*>(other.m_bytes));

			for (std::size_t i = 0; i < other.m_size; ++i)
				emplace(data[(other.m_readIndex + i) % Capacity]);
		}

		return *this;
	}

	auto& operator=(queue<ValueType, Capacity>&& other)
	{
		if (this != &other)
		{
			clear();

			ValueType* data = std::launder(reinterpret_cast<ValueType*>(other.m_bytes));
			for (std::size_t i = 0; i < other.m_size; ++i)
				emplace(std::move(data[(other.m_readIndex + i) % Capacity]));
			
			other.clear();
		}

		return *this;
	}

	~queue()
	{
		clear();
	}

	// METHODS & STUFF

	template <typename... Ts> requires std::constructible_from<ValueType, Ts...>
	void emplace(Ts&&... args)
	{
		if (m_size == Capacity)
			throw std::runtime_error{ "Queue is at capacity" };

		ValueType* ptr = GetPtr(m_writeIndex);
		new (ptr) ValueType(std::forward<Ts>(args)...);

		m_writeIndex = (m_writeIndex + 1) % Capacity;
		++m_size;
	}

	void push(const ValueType& value) requires std::is_copy_constructible_v<ValueType>
	{
		emplace(value);
	}

	void push(ValueType&& value)
	{
		emplace(std::move(value));
	}

	ValueType pop()
	{
		if (m_size == 0)
			throw std::runtime_error{ "Queue is empty" };

		ValueType output{ std::move(*GetPtr(m_readIndex)) };
		PopWithoutReturn();

		return output;
	}

	void clear()
	{
		while (m_size > 0)
			PopWithoutReturn();
	}

	ValueType& peek()
	{
		if (m_size == 0)
			throw std::runtime_error{ "Queue is empty" };

		return *GetPtr(m_readIndex);
	}

	const ValueType& peek() const
	{
		if (m_size == 0)
			throw std::runtime_error{ "Queue is empty" };

		return *GetPtr(m_readIndex);
	}

	std::size_t size() const noexcept
	{
		return m_size;
	}

	bool empty() const noexcept
	{
		return m_size == 0;
	}

	static constexpr std::size_t capacity() noexcept
	{
		return Capacity;
	}

private:

	void PopWithoutReturn()
	{
		ValueType* ptr = GetPtr(m_readIndex);
		ptr->~ValueType();
		m_readIndex = (m_readIndex + 1) % Capacity;
		--m_size;
	}

	ValueType* GetPtr(std::size_t index)
	{
		return std::launder(reinterpret_cast<ValueType*>(m_bytes)) + index;
	}

	const ValueType* GetPtr(std::size_t index) const
	{
		return std::launder(reinterpret_cast<const ValueType*>(m_bytes)) + index;
	}

	alignas(ValueType) std::byte m_bytes[sizeof(ValueType) * Capacity];
	std::size_t m_readIndex,
				m_writeIndex,
				m_size;
};
