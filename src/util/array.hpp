#ifndef ARRAY_HPP
#define ARRAY_HPP

#include "util/common.hpp"
#include "util/log.hpp"

namespace bolt
{

	template<typename T>
	struct Array;
	template <typename T>
	struct DArray;
	template<typename T>
	Find_Result find_in_array(DArray<T>& array, T& elem);
	template<typename T>
	void sort_array(DArray<T>& arr, bool (*CompareFunc)(T& a, T& b));

	template<typename T>
	struct Array {
		T* data = nullptr;
		size_t count = 0;

		bool in_bounds(int index) {
			return index >= 0 && index < count;
		}

		T& get(int index) {
			if (!in_bounds(index))
			{
				panic("Out of bounds array access");
			}
			return data[index];
		}
		T& operator[](int index) { return data[index]; }

		Array() {}
		Array(T* d, size_t c) : data(d), count(c) {}

		T* begin()
		{
			return data;
		}

		T* end()
		{
			return data + count;
		}

		const T* begin() const
		{
			return data;
		}

		const T* end() const
		{
			return data + count;
		}
	};

	template <typename T>
	struct DArray {
	private:
		T* m_data = NULL;
		int m_size = 0;
		int m_cap = 0;

	public:
		const T * data() const { return m_data; }
		int size() const { return m_size; }

		Array<T> to_array()
		{
			return Array<T>(m_data, m_size);
		}

		DArray() {}
		DArray(int cap) {
			m_data = new T[cap]();
			m_cap = cap;
		}

		DArray(int cap, bool mark)
		{
			m_data = new T[cap]();
			m_cap = cap;
			if (mark)
			{
				m_size = cap;
			}
		}

		// for special use case when you are using this more as an allocator
		void mark_full() {
			m_size = m_cap;
		}

		void discard_data() {
			m_size = 0;
		}

		void reset() {
			if (m_data)
			{
				delete[](m_data);
				m_data = nullptr;

				m_size = 0;
				m_cap = 0;
			}
		}

		void reset_fields() {
			m_data = nullptr;
			m_size = 0;
			m_cap = 0;
		}

		bool in_bounds(int index) const {
			return index < m_size && index >= 0;
		}

		T& operator[](int index) const {
			return m_data[index];
		}

		T get(int index) const {
			if (!in_bounds(index)) panic("Out of bounds array access");
			return m_data[index];
		}

		T get_or_default(int index) const {
			if (!in_bounds(index)) return T();
			return m_data[index];
		}

		T& get_ref(int index) const {
			if (!in_bounds(index)) panic("Out of bounds array access");
			return m_data[index];
		}

		T* get_ptr(int index) const {
			if (!in_bounds(index)) panic("Out of bounds array access");
			return &m_data[index];
		}

		T* get_ptr_or_null(int index) const {
			if (!in_bounds(index)) return nullptr;
			return &m_data[index];
		}

		T* get_last() const
		{
			if (m_size < 1)
			{
				return nullptr;
			}

			return &m_data[m_size - 1];
		}

		int add(const T& elem) {
			int ret_index = m_size;
			if (m_size + 1 > m_cap)
			{
				grow();
			}

			m_data[m_size] = std::move(elem);
			m_size += 1;
			return ret_index;
		}

		int add(T&& elem) {
			int ret_index = m_size;
			if (m_size + 1 > m_cap)
			{
				grow();
			}

			m_data[m_size] = std::move(elem);
			m_size += 1;
			return ret_index;
		}

		int add_array(T* elems, int count)
		{
			ensure_size(m_size + count);

			for (int i = 0; i < count; i++)
			{
				m_data[m_size + i] = elems[i];
			}

			int start = m_size;
			m_size += count;

			return start;
		}

		void remove_shift(int index) {
			if (!in_bounds(index)) {
				panic("Out of bounds array access");
			}

			for (int i = index; i < m_size-1; i++) {
				m_data[i] = m_data[i+1];
			}

			m_size -= 1;
		}

		void remove(int index) {
			if (!in_bounds(index)) {
				panic("Out of bounds array access");
			}

			m_size -= 1;

			m_data[index] = m_data[m_size];
		}

		void replace(T elem, int index)
		{
			if (!in_bounds(index)) {
				panic("Out of bounds array access");
			}

			m_data[index] = elem;
		}

		void insert(T elem, int index)
		{
			if (!(index == m_size || in_bounds(index))) {
				panic("Out of bounds array access");
			}

			if (m_size + 1 > m_cap)
			{
				grow();
			}

			for (int i = m_size; i > index; i -= 1)
			{
				m_data[i] = m_data[i - 1];
			}

			m_data[index] = elem;

			m_size += 1;
		}

		int add_unique(T elem) {
			Find_Result find_result = find_in_array(*this, elem);
			if (find_result.found)
			{
				return find_result.index;
			}

			return add(elem);
		}

		bool is_empty()	const {
			return m_size == 0;
		}

		void switch_items(int a, int b)
		{
			if (!(in_bounds(a) && in_bounds(b))) panic("Out of bounds array access trying to switch items");
			if (a == b) return;
			T tmp = std::move(m_data[a]);
			m_data[a] = std::move(m_data[b]);
			m_data[b] = std::move(tmp);
		}

		T pop()	{
			if (is_empty())
			{
				panic("Trying to pop from empty array");
			}

			m_size -= 1;
			return m_data[m_size];
		}

		void free()	{
			reset();
		}

		void ensure_size(int capacity) {
			if (m_cap < capacity) {
				resize(capacity);
			}
		}

		void resize(int size) {
			T* new_buffer = new T[size]();

			int new_size = (size < m_size) ? size : m_size;

			for (int i = 0; i < new_size; i++) {
				new_buffer[i] = m_data[i];
			}

			if (m_data) {
				delete[] m_data;
			}

			m_data = new_buffer;
			m_cap = size;
			m_size = new_size;
		}

		T* begin() {
			return m_data;
		}

		T* end() {
			return m_data + m_size;
		}

		const T* begin() const {
			return m_data;
		}

		const T* end() const {
			return m_data + m_size;
		}

	private:
		// there is an edge case where the add operation can refer to old memory we are deleting
		// but let's say we assume no aliasing
		void grow() {
			int ncap = m_cap ? (m_cap * 2) : 8;
			T* ndata = new T[ncap]();
			if (m_size > m_cap) panic("Invalid dynamic array");
			for (int i = 0; i < m_size; i++)
			{
				ndata[i] = std::move(m_data[i]);
			}
			delete[](m_data);
			m_data = ndata;
			m_cap = ncap;
		}
	};

	template<typename T>
	struct FreeArray
	{
		struct Element {
			T data = {};
			int next = 0;
			int prev = 0;
			bool occupied = false;

			Element() {}
			Element(T& d, int n, int p, bool o) : data(d), next(n), prev(p), occupied(o)
			{}
		};

		FreeArray() {}
		FreeArray(DArray<T>& from)
			: arr(from), free_slot(from.size()), count(0)
		{
			int i = 0;
			for (auto& elem : arr)
			{
				elem.next = i;
				elem.prev = i;
				elem.occupied = true;
				i += 1;
			}
		}

		DArray<Element> arr = {};
		int free_slot = 0;
		int count = 0;

		void mark_full()
		{
			if (is_free_slot_valid()) panic("Invalid use of FreeArray::mark_full");
			arr.mark_full();
			count = arr.size();
			for (int i = 0; i < count; i++)
			{
				arr[i].next = i;
				arr[i].prev = i;
				arr[i].occupied = true;
			}
		}

		T& get(int index)
		{
			if (!in_bounds(index))
			{
				panic("Out of bounds access on FreeArray");
			}

			if (!arr[index].occupied)
			{
				panic("Accessing to empty slot on FreeArray");
			}

			return arr[index].data;
		}

		T& operator[](int index)
		{
			return arr[index].data;
		}

		void ensure_size(int capacity) {
			arr.ensure_size(capacity);
		}

		bool in_bounds(int index) const
		{
			return index >= 0 && index < arr.size();
		}

		bool is_free_slot_valid() const
		{
			return in_bounds(free_slot) && !arr.get_ptr(free_slot)->occupied;
		}

		int add_to_tail(T& elem)
		{
			int size = arr.size();
			return arr.add(Element(elem, size, size, true));
		}

		int add(T& elem)
		{
			count += 1;

			if (arr.size() == 0)
			{
				return add_to_tail(elem);
			}

			if (in_bounds(free_slot))
			{
				Element *slot = arr.get_ptr(free_slot);

				// if this is false, remove did a bad job
				ASSERT_DEBUG(slot->prev == free_slot);

				if (!slot->occupied)
				{
					int fs = free_slot;
					slot->data = std::move(elem);
					slot->occupied = true;

					int next_idx = slot->next;
					bool next_is_valid = false;
					if (in_bounds(next_idx))
					{
						Element *next = arr.get_ptr(next_idx);
						if (!next->occupied)
						{
							free_slot = next_idx;
							arr.get_ptr(next_idx)->prev = next_idx;
							next_is_valid = true;
						}
					}

					if (!next_is_valid) free_slot = arr.size();

					return fs;
				}
			}

			return add_to_tail(elem);
		}

		void remove(int index)
		{
			count -= 1;

			if (!in_bounds(index))
			{
				panic("Out of bounds array access in FreeArray::remove");
			}

			Element* slot = arr.get_ptr(index);
			if (!slot->occupied)
			{
				panic("Removing an empty slot in a FreeArray");
			}

			slot->occupied = false;
			slot->next = index;
			slot->prev = index;

			if (!is_free_slot_valid())
			{
				free_slot = index;
				return;
			}

			if (index < free_slot)
			{
				slot->next = free_slot;
				arr.get_ptr(free_slot)->prev = index;
				free_slot = index;
				return;
			}

			int prev_idx = free_slot;
			while (true)
			{
				Element* curr = arr.get_ptr(prev_idx);
				int next_idx = curr->next;

				if (next_idx == prev_idx ||
					!in_bounds(next_idx) ||
					arr.get_ptr(next_idx)->occupied ||
					next_idx > index)
				{
					break;
				}

				prev_idx = next_idx;
			}

			Element* prev_elem = arr.get_ptr(prev_idx);
			int after_idx = prev_elem->next;

			slot->prev = prev_idx;
			prev_elem->next = index;

			if (after_idx != prev_idx && in_bounds(after_idx) && !arr.get_ptr(after_idx)->occupied)
			{
				slot->next = after_idx;
				arr.get_ptr(after_idx)->prev = index;
			}
		}

		struct Iterator
		{
			FreeArray *self = nullptr;
			int index = 0;

			Iterator(FreeArray *s) : self(s) {}

			void skip_empty()
			{
				while (index < self->arr.size() && !self->arr[index].occupied)
				{
					index += 1;
				}
			}

			T& operator*() const
			{
				return self->arr[index].data;
			}

			T *operator->() const
			{
				return &self->arr[index].data;
			}

			Iterator& operator++()
			{
				index += 1;
				skip_empty();
				return *this;
			}

			bool operator!=(const Iterator& other) const
			{
				return self != other.self || index != other.index;
			}
		};

		Iterator begin()
		{
			Iterator iter = Iterator(this);
			iter.skip_empty();
			return iter;
		}

		Iterator end()
		{
			Iterator iter = Iterator(this);
			iter.index = arr.size();
			return iter;
		}

		int next_slot(int prev) const
		{
			Element *elem = arr.get_ptr(prev);
			if (elem->occupied) return -1;
			if (elem->next == prev) return -1;
			return elem->next;
		}

		bool is_healthy() const
		{
			DArray<bool> mark (arr.size(), true);

			if (is_free_slot_valid())
			{
				int it = free_slot;
				if (free_slot != arr.get_ptr(it)->prev)
				{
					mark.reset();
					return false;
				}

				int last = -1;
				while (it != -1)
				{
					Element *elem = arr.get_ptr(it);
					if (elem->occupied)
					{
						mark.reset();
						return false;
					}

					if (last != -1 && last >= it)
					{
						mark.reset();
						return false;
					}

					mark [it] = true;
					last = it;
					it = next_slot(it);
				}
			}

			for (int i = 0; i < arr.size(); i++)
			{
				if (!(arr[i].occupied ^ mark[i]))
				{
					mark.reset();
					return false;
				}
			}

			mark.reset();

			return true;
		}
	};

	template<typename T>
	Find_Result find_in_array(DArray<T>& array, T& elem) {
		for (int i = 0; i < array.size(); i++)
		{
			if (array[i] == elem)
			{
				return Find_Result{ i, true };
			}
		}

		return Find_Result{ 0, false };
	}

	// simple
	// compare is true if a is greater
	template<typename T>
	void sort_array(DArray<T>& arr, bool (*CompareFunc)(T& a, T& b))
	{
		for (int i = 0; i < arr.size(); i++)
		{
			int minIndex = i;

			for (int j = i + 1; j < arr.size(); j++)
			{
				if (CompareFunc(arr.get_ref(minIndex), arr.get_ref(j)))
				{
					minIndex = j;
				}
			}

			arr.switch_items(i, minIndex);
		}
	}

} // namespace

#endif // ARRAY_HPP