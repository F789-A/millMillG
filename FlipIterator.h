#pragma once
#include "Subset.h"

using ivector = std::vector<int>;
using itable = std::vector<ivector>;

class FlipIterator
{
public:
	FlipIterator(const ivector& startPrice, const int k, const ivector& upperBound);

	FlipIterator& operator++();
	const std::vector<int>& operator*() const;

	bool End() const;

private:
	const ivector& startPrice;
	const ivector& upperBounds;
	std::vector<int> current;
	SubsetIterator subsetIterator;
};