#ifndef TESTHELPERS_HPP
#define TESTHELPERS_HPP

#include <QMap>
#include <QSharedPointer>
#include "Resolver/Resolver.hpp"

// A tiny in-memory Resolver used to test the Data/Table classes without
// pulling in the whole table model machinery.
template <typename T>
class MapResolver : public Resolver<T>
{
public:
	using Pointer = typename Resolver<T>::Pointer;

	void add(int id, const Pointer& pointer)
	{
		m_entries.insert(id, pointer);
	}

	Pointer resolve(int id) const override
	{
		return m_entries.value(id);
	}

private:
	QMap<int, Pointer> m_entries;
};

#endif // TESTHELPERS_HPP
