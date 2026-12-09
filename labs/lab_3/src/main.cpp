import std;
import linked_list;

namespace
{
    struct stats
    {
        std::size_t comparison_count{0}; // счётчик сравнений
        std::size_t copy_count{0};       // счётчик копирований
    };

    bool isLess(const int &left, const int &right, stats &counts)
    {
        ++counts.comparison_count;
        return left < right;
    }

    void swapValues(int &left, int &right, stats &counts)
    {
        std::swap(left, right);
        counts.copy_count += 3;
    }

    Node<int> *findSmallestNode(Node<int> *first, const Node<int> *head, stats &counts)
    {
        Node<int> *smallest{first};
        for (Node<int> *node{first->link_next}; node != head; node = node->link_next)
        {
            if (isLess(node->value, smallest->value, counts))
            {
                smallest = node;
            }
        }
        return smallest;
    }

    stats sortBySelection(std::vector<int> &values)
    {
        stats counts{};
        if (values.size() < 2)
        {
            return counts;
        }

        LinkedList<int> list{};
        for (const int &value : values)
        {
            list.push_tail(value);
            ++counts.copy_count;
        }

        Node<int> *const head{list.getHeadNode()};
        Node<int> *node{head};
        for (int &value : values)
        {
            Node<int> *const smallest{findSmallestNode(node, head, counts)};
            if (smallest != node)
            {
                swapValues(node->value, smallest->value, counts);
            }

            value = node->value;
            ++counts.copy_count;
            node = node->link_next;
        }
        return counts;
    }

    void insertWithGap(std::vector<int> &values, std::size_t position,
                       std::size_t gap, stats &counts)
    {
        if (!isLess(values[position], values[position - gap], counts))
        {
            return;
        }

        const int value{values[position]};
        ++counts.copy_count;

        do
        {
            values[position] = values[position - gap];
            ++counts.copy_count;
            position -= gap;
        } while (position >= gap && isLess(value, values[position - gap], counts));

        values[position] = value;
        ++counts.copy_count;
    }

    stats sortByShell(std::vector<int> &values)
    {
        stats counts{};
        for (std::size_t gap{values.size() / 2}; gap > 0; gap /= 2)
        {
            for (std::size_t position{gap}; position < values.size(); ++position)
            {
                insertWithGap(values, position, gap, counts);
            }
        }
        return counts;
    }

    void siftDown(std::vector<int> &values, std::size_t parent,
                  std::size_t heapSize, stats &counts)
    {
        while (parent < heapSize / 2)
        {
            std::size_t child{2 * parent + 1};
            if (child + 1 < heapSize && isLess(values[child], values[child + 1], counts))
            {
                ++child;
            }
            if (!isLess(values[parent], values[child], counts))
            {
                return;
            }

            swapValues(values[parent], values[child], counts);
            parent = child;
        }
    }

    stats sortByHeap(std::vector<int> &values)
    {
        stats counts{};
        for (std::size_t position{values.size() / 2}; position > 0; --position)
        {
            siftDown(values, position - 1, values.size(), counts);
        }

        for (std::size_t heapSize{values.size()}; heapSize > 1; --heapSize)
        {
            swapValues(values.front(), values[heapSize - 1], counts);
            siftDown(values, 0, heapSize - 1, counts);
        }
        return counts;
    }

    struct Sort
    {
        std::string_view name;
        stats (*run)(std::vector<int> &);
    };

    constexpr std::array sorts{
        Sort{"selection", sortBySelection},
        Sort{"shell", sortByShell},
        Sort{"heap", sortByHeap}};

    constexpr std::array sizes{1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 25000, 50000};
    constexpr int randomTrials{100};
    constexpr int ascendingTrial{randomTrials};
    constexpr int descendingTrial{ascendingTrial + 1};
    constexpr int trialCount{descendingTrial + 1};
    constexpr std::size_t seed{42};
    constexpr int threadCount{8};

    using Inputs = std::array<std::vector<int>, trialCount>;
    using SortCounts = std::array<stats, sorts.size()>;
    using TrialCounts = std::array<SortCounts, trialCount>;

    SortCounts measureSorts(const std::vector<int> &input)
    {
        SortCounts counts{};
        for (std::size_t index{0}; index < sorts.size(); ++index)
        {
            std::vector<int> values{input};
            counts[index] = sorts[index].run(values);
        }
        return counts;
    }

    Inputs makeInputs(int size, std::mt19937 &engine)
    {
        constexpr int minValue{-1000000};
        constexpr int maxValue{1000000};
        std::uniform_int_distribution<int> distribution{minValue, maxValue};
        Inputs inputs{};

        for (int trial{0}; trial < randomTrials; ++trial)
        {
            inputs[trial].resize(static_cast<std::size_t>(size));
            for (int &value : inputs[trial])
            {
                value = distribution(engine);
            }
        }

        auto &ascending{inputs[ascendingTrial]};
        auto &descending{inputs[descendingTrial]};
        ascending.reserve(static_cast<std::size_t>(size));
        descending.reserve(static_cast<std::size_t>(size));
        for (int i{0}; i < size; ++i)
        {
            ascending.push_back(i);
            descending.push_back(size - 1 - i);
        }
        return inputs;
    }

    TrialCounts measureInputs(const Inputs &inputs)
    {
        TrialCounts counts{};
        // OpenMP требует канонической формы цикла "var = lb", фигурные скобки здесь недопустимы
#pragma omp parallel for schedule(static) num_threads(threadCount)
        for (int trial = 0; trial < trialCount; ++trial)
        {
            counts[trial] = measureSorts(inputs[trial]);
        }
        return counts;
    }

    void printMeasurements(int size, std::string_view inputOrder,
                           std::span<const SortCounts> trials)
    {
        const double divisor{static_cast<double>(trials.size())};
        for (std::size_t index{0}; index < sorts.size(); ++index)
        {
            double comparisons{0};
            double copies{0};
            for (const SortCounts &counts : trials)
            {
                comparisons += static_cast<double>(counts[index].comparison_count);
                copies += static_cast<double>(counts[index].copy_count);
            }
            std::println("{},{},{},{},{},{:.2f},{:.2f}", sorts[index].name, inputOrder,
                         size, trials.size(), seed, comparisons / divisor, copies / divisor);
        }
    }

    void runExperiment()
    {
        std::mt19937 engine{seed};
        std::println("algorithm,input_order,size,trials,seed,comparisons,copies");
        for (const int size : sizes)
        {
            const Inputs inputs{makeInputs(size, engine)};
            const TrialCounts counts{measureInputs(inputs)};
            const std::span<const SortCounts> trials{counts};
            printMeasurements(size, "random", trials.first(randomTrials));
            printMeasurements(size, "ascending", trials.subspan(ascendingTrial, 1));
            printMeasurements(size, "descending", trials.subspan(descendingTrial, 1));
            std::cout.flush();
        }
    }
}

int main()
{
    runExperiment();
}