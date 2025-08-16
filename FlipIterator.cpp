#include "FlipIterator.h"

FlipIterator::FlipIterator(const ivector& startPrice, const int k, const ivector& upperBound)
	: subsetIterator(startPrice.size(), k), startPrice(startPrice), current(startPrice), upperBounds(upperBound)
{
	const std::vector<int>& facilities = *subsetIterator;

	for (auto k : facilities)
	{
		current[k] = 0;
	}

}

FlipIterator& FlipIterator::operator++()
{
	const std::vector<int>& facilities = *subsetIterator;

	for (int i = 0; i < facilities.size(); ++i)
	{
		int j = facilities[i];

		++current[j];
		if (current[j] > upperBounds[j])
		{
			current[j] = 0;
			if (i == facilities.size() - 1)
			{
				for (auto k : facilities)
				{
					current[k] = startPrice[k];
				}
				++subsetIterator;
				if (!subsetIterator.End())
				{
					for (auto k : facilities)
					{
						current[k] = 0;
					}
				}
			}
		}
		else
		{
			break;
		}
	}

	return *this;
}

const std::vector<int>& FlipIterator::operator*() const
{
	return current;
}

bool FlipIterator::End() const
{
	return subsetIterator.End();
}