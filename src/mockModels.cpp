#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <variant>
#include <functional>
#include <stdexcept>
#include <optional> // Include this header for std::optional
#include <limits>
#include <stdexcept>
#include <utility> // for std::pair

using namespace std;

// Define the type of data a column can hold (string or numeric)
using ColumnData = std::variant<std::vector<std::string>, std::vector<double>>;

class DataSet {
public:
    void addColumn(const std::string& columnName, const ColumnData& data) ;
    const ColumnData& getColumn(const std::string& columnName) const ;
    size_t getRowCount() const ;
    bool hasColumn(const std::string& columnName) const ;

private:
    size_t getRowCount(const ColumnData& data) const ;

    std::unordered_map<std::string, ColumnData> columns;
    size_t rowCount = 0;

};


// Event system for notifying when properties change
class Event {
public:
    void connect(const std::function<void()>& listener) {
        listeners.push_back(listener);
    }

    void fire() {
        for (auto& listener : listeners) {
            listener();
        }
    }

private:
    std::vector<std::function<void()>> listeners;
};


// DataRole: Represents a column in the DataSet
class DataRole {
public:
    DataRole(const std::string& name) : name(name) {}

    void setColumnName(const std::string& columnName) {
        this->columnName = columnName;
        onChange.fire();
    }

    std::string getColumnName() const {
        return columnName;
    }

    const ColumnData& getData(const DataSet& dataSet) const {
        if (columnName.empty()) {
            throw std::runtime_error("DataRole '" + name + "' is not assigned a column.");
        }
        return dataSet.getColumn(columnName);
    }

    Event onChange;

private:
    std::string name;
    std::string columnName;
};

// DataSet: Represents tabular data
    void DataSet::addColumn(const std::string& columnName, const ColumnData& data) {
        if (columns.find(columnName) != columns.end()) {
            throw std::invalid_argument("Column '" + columnName + "' already exists.");
        }

        if (!columns.empty() && getRowCount(data) != rowCount) {
            throw std::invalid_argument("All columns must have the same number of rows.");
        }

        columns[columnName] = data;
        rowCount = getRowCount(data);
    };

    const ColumnData& DataSet::getColumn(const std::string& columnName) const {
        auto it = columns.find(columnName);
        if (it == columns.end()) {
            throw std::invalid_argument("Column '" + columnName + "' does not exist.");
        }
        return it->second;
    };

    size_t DataSet::getRowCount() const {
        return rowCount;
    };

    bool DataSet::hasColumn(const std::string& columnName) const {
        return columns.find(columnName) != columns.end();
    };

    size_t DataSet::getRowCount(const ColumnData& data) const {
        return std::visit([](const auto& col) { return col.size(); }, data);
    };

// Base class for all data-visualizations
class DataVisualization {
public:
    virtual ~DataVisualization() = default;
};

// XY-data-visualization base class
class XYDataVisualization : public DataVisualization {};

// Circular-data-visualization base class
class CircularDataVisualization : public DataVisualization {};

// BarChart model
class BarChart : public XYDataVisualization {
public:
    DataRole category{"category"};
    DataRole response{"response"};
};

// LineChart model
class LineChart : public XYDataVisualization {
public:
    DataRole category{"category"};
    DataRole response{"response"};
};

// ScatterPlot model
class ScatterPlot : public XYDataVisualization {
public:
    DataRole x{"x"};
    DataRole y{"y"};
};

// PieChart model
class PieChart : public CircularDataVisualization {
public:
    DataRole category{"category"};
    DataRole response{"response"};
};

// Base class for all Layouts
class Layout {
public:
    virtual ~Layout() = default;

    // Pure abstract function to get the visualizations
    virtual const std::vector<std::shared_ptr<DataVisualization>>& getVisualizations() const = 0;
};

// LayoutXY: For XY-data-visualizations
class LayoutXY : public Layout {
public:
    // Add a new visualization to the layout
    void addVisualization(std::shared_ptr<XYDataVisualization> visualization) {
        visualizations.push_back(std::move(visualization));
    }

    // Override getVisualizations to return the list of visualizations
    const std::vector<std::shared_ptr<DataVisualization>>& getVisualizations() const override {
        return reinterpret_cast<const std::vector<std::shared_ptr<DataVisualization>>&>(visualizations);
    }

private:
    std::vector<std::shared_ptr<XYDataVisualization>> visualizations; // List of XY visualizations
};

class LayoutCircular : public Layout {
public:
    // Add a new visualization to the layout
    void addVisualization(std::shared_ptr<CircularDataVisualization> visualization) {
        visualizations.push_back(std::move(visualization));
    }

    // Override getVisualizations to return the list of visualizations
    const std::vector<std::shared_ptr<DataVisualization>>& getVisualizations() const override {
        return reinterpret_cast<const std::vector<std::shared_ptr<DataVisualization>>&>(visualizations);
    }

private:
    std::vector<std::shared_ptr<CircularDataVisualization>> visualizations; // List of circular visualizations
};

class Graph {
public:
    void setLayout(std::shared_ptr<Layout> layout) {
        this->layout = layout;
    }

    std::shared_ptr<Layout> getLayout() const {
        return layout;
    }

    void setDataSet(std::shared_ptr<DataSet> dataSet) {
        this->dataSet = dataSet;
    }

    std::shared_ptr<DataSet> getDataSet() const {
        return dataSet;
    }

private:
    std::shared_ptr<Layout> layout;
    std::shared_ptr<DataSet> dataSet;
};

class AbstractRange {
public:
    virtual ~AbstractRange() = default;

    // Pure virtual function to reset the range
    virtual void reset() = 0;
};
class NumericRange : public AbstractRange {
public:
    // Constructor initializes the range to an empty state
    NumericRange() {
        reset();
    }

    // Reset the range to its initial state
    void reset() override {
        minOverride = std::nullopt;
        maxOverride = std::nullopt;
        minValue = std::numeric_limits<double>::max();
        maxValue = std::numeric_limits<double>::lowest();
        isEmpty = true;
    }

    // Set a minimum override value
    void setMinOverride(double value) {
        minOverride = value;
    }

    // Set a maximum override value
    void setMaxOverride(double value) {
        maxOverride = value;
    }

    // Add a range specified by a minimum and maximum value
    void addRange(double min, double max) {
        if (min > max) {
            throw std::invalid_argument("Minimum value cannot be greater than maximum value.");
        }

        if (isEmpty) {
            minValue = min;
            maxValue = max;
            isEmpty = false;
        } else {
            if (min < minValue) {
                minValue = min;
            }
            if (max > maxValue) {
                maxValue = max;
            }
        }
    }

    // Get the current range as a pair (min, max)
    std::pair<double, double> getRange() const {
        if (isEmpty && !minOverride && !maxOverride) {
            throw std::runtime_error("No range has been specified.");
        }

        double effectiveMin = minOverride.has_value() ? minOverride.value() : minValue;
        double effectiveMax = maxOverride.has_value() ? maxOverride.value() : maxValue;

        if (effectiveMin > effectiveMax) {
            throw std::runtime_error("Invalid range: minimum value is greater than maximum value.");
        }

        return {effectiveMin, effectiveMax};
    }

private:
    std::optional<double> minOverride; // Optional minimum override value
    std::optional<double> maxOverride; // Optional maximum override value
    double minValue;                   // Minimum value of added ranges
    double maxValue;                   // Maximum value of added ranges
    bool isEmpty;                      // Whether the range is empty
};
// Base class for all data-visualization renderers
class DataVisualizationRenderer {
public:
    virtual ~DataVisualizationRenderer() = default;

    // Common interface for rendering
    virtual void render() = 0;

    // Set the DataSet used by the renderer
    void setDataSet(std::shared_ptr<DataSet> dataSet) {
        this->dataSet = dataSet;
    }

    // Get the DataSet used by the renderer
    std::shared_ptr<DataSet> getDataSet() const {
        return dataSet;
    }

protected:
    std::shared_ptr<DataSet> dataSet; // The DataSet used by the renderer
};

// Base class for all x-Axis/Y-Axis (2D) data-visualization renderers
class XYDataVisualizationRenderer : public DataVisualizationRenderer {
public:
    virtual ~XYDataVisualizationRenderer() = default;

    // Pure virtual functions for rendering
    virtual std::pair<double, double> getXRange() const = 0;
    virtual std::pair<double, double> getYRange() const = 0;

    // Pure abstract accessors for XAxisRange and YAxisRange
    virtual const AbstractRange& getXAxisRange() const = 0;
    virtual const AbstractRange& getYAxisRange() const = 0;

protected:
    // Abstract methods to be implemented by derived classes
    virtual const ColumnData& getXColumn() const = 0;
    virtual const ColumnData& getYColumn() const = 0;

    // Helper function to compute the range of a column
    std::pair<double, double> getRange(const ColumnData& column) const {
        return std::visit(
            [](const auto& values) -> std::pair<double, double> {
                if (values.empty()) {
                    throw std::runtime_error("Column is empty, range cannot be determined.");
                }

                // Check if column contains numeric data
                using ValueType = typename std::decay<decltype(values[0])>::type;
                if constexpr (std::is_arithmetic<ValueType>::value) {
                    auto [minIt, maxIt] = std::minmax_element(values.begin(), values.end());
                    return { *minIt, *maxIt };
                } else {
                    throw std::runtime_error("Column contains non-numeric data, range cannot be determined.");
                }
            },
            column);
    }
};

class BarChartRenderer : public XYDataVisualizationRenderer {
public:
    explicit BarChartRenderer(std::shared_ptr<BarChart> barChart)
        : barChart(std::move(barChart)) {}

    // Override render function
    void render() override {
        std::cout << "Rendering BarChart with category: "
                  << barChart->category.getColumnName()
                  << " and response: "
                  << barChart->response.getColumnName()
                  << std::endl;
    }

    // Implement the getXRange function
    std::pair<double, double> getXRange() const override {
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }
        return getRange(getXColumn());
    }

    // Implement the getYRange function
    std::pair<double, double> getYRange() const override {
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }
        return getRange(getYColumn());
    }

    // Implement the XAxisRange accessor
    const AbstractRange& getXAxisRange() const override {
        return xAxisRange;
    }

    // Implement the YAxisRange accessor
    const AbstractRange& getYAxisRange() const override {
        return yAxisRange;
    }

protected:
    // Retrieve the x-axis column (category) from the DataSet
    const ColumnData& getXColumn() const override {
        return barChart->category.getData(*dataSet);
    }

    // Retrieve the y-axis column (response) from the DataSet
    const ColumnData& getYColumn() const override {
        return barChart->response.getData(*dataSet);
    }

protected:
    std::shared_ptr<BarChart> barChart; // The BarChart model
    NumericRange xAxisRange;            // X-axis range
    NumericRange yAxisRange;            // Y-axis range
};

// BarChartRenderer: Responsible for rendering the BarChart model
class BarChartRenderer1 : public BarChartRenderer {
public:
    explicit BarChartRenderer1(std::shared_ptr<BarChart> barChart)
       : BarChartRenderer(std::move(barChart)) {} // Properly initialize the base class

    void render() override {
        std::cout << "Rendering BarChart with category: "
                  << barChart->category.getColumnName()
                  << " and response: "
                  << barChart->response.getColumnName()
                  << std::endl;
    }

};
    
class BarChartRenderer2 : public BarChartRenderer {
public:
    explicit BarChartRenderer2(std::shared_ptr<BarChart> barChart)
       : BarChartRenderer(std::move(barChart)) {} // Properly initialize the base class

    void render() override {
        // Ensure the DataSet is set
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }

        // Retrieve the category and response column data from the DataSet
        const auto& categoryColumn = barChart->category.getData(*dataSet);
        const auto& responseColumn = barChart->response.getData(*dataSet);

        // Print the values from the columns
        std::cout << "Rendering BarChart:" << std::endl;

        // Match column types using std::visit since ColumnData is a std::variant
        std::visit(
            [&](const auto& categories) {
                std::visit(
                    [&](const auto& responses) {
                        // Ensure the two columns have the same number of rows
                        if (categories.size() != responses.size()) {
                            throw std::runtime_error("Category and response columns must have the same number of rows.");
                        }

                        // Iterate through the rows and print the category/response pairs
                        for (size_t i = 0; i < categories.size(); ++i) {
                            std::cout << "  " << categories[i] << ": " << responses[i] << std::endl;
                        }
                    },
                    responseColumn);
            },
            categoryColumn);
    }

};

class LineChartRenderer : public XYDataVisualizationRenderer {
public:
    // Constructor that accepts a shared pointer to a LineChart model
    explicit LineChartRenderer(std::shared_ptr<LineChart> lineChart)
        : lineChart(std::move(lineChart)) {}

    // Override the render function
    void render() override {
        std::cout << "Rendering LineChart with category (X-axis): "
                  << lineChart->category.getColumnName()
                  << " and response (Y-axis): "
                  << lineChart->response.getColumnName()
                  << std::endl;

        // Ensure the DataSet is set
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }

        // Retrieve the category and response column data from the DataSet
        const auto& categoryColumn = lineChart->category.getData(*dataSet);
        const auto& responseColumn = lineChart->response.getData(*dataSet);

        // Match column types using std::visit since ColumnData is a std::variant
        std::visit(
            [&](const auto& categories) {
                std::visit(
                    [&](const auto& responses) {
                        // Ensure the two columns have the same number of rows
                        if (categories.size() != responses.size()) {
                            throw std::runtime_error("Category and response columns must have the same number of rows.");
                        }

                        // Iterate through the rows and print the category/response pairs
                        for (size_t i = 0; i < categories.size(); ++i) {
                            std::cout << "  (" << categories[i] << ", " << responses[i] << ")" << std::endl;
                        }
                    },
                    responseColumn);
            },
            categoryColumn);
    }

    // Implement the getXRange function
    std::pair<double, double> getXRange() const override {
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }
        return getRange(getXColumn());
    }

    // Implement the getYRange function
    std::pair<double, double> getYRange() const override {
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }
        return getRange(getYColumn());
    }

    // Implement the XAxisRange accessor
    const AbstractRange& getXAxisRange() const override {
        return xAxisRange;
    }

    // Implement the YAxisRange accessor
    const AbstractRange& getYAxisRange() const override {
        return yAxisRange;
    }

protected:
    // Retrieve the x-axis column (category) from the DataSet
    const ColumnData& getXColumn() const override {
        return lineChart->category.getData(*dataSet);
    }

    // Retrieve the y-axis column (response) from the DataSet
    const ColumnData& getYColumn() const override {
        return lineChart->response.getData(*dataSet);
    }

private:
    std::shared_ptr<LineChart> lineChart; // The LineChart model
    NumericRange xAxisRange;              // X-axis range
    NumericRange yAxisRange;              // Y-axis range
};


class ScatterPlotRenderer : public XYDataVisualizationRenderer {
public:
    // Constructor that accepts a shared pointer to a ScatterPlot model
    explicit ScatterPlotRenderer(std::shared_ptr<ScatterPlot> scatterPlot)
        : scatterPlot(std::move(scatterPlot)) {}

    // Override the render function
    void render() override {
        std::cout << "Rendering ScatterPlot with X-axis: "
                  << scatterPlot->x.getColumnName()
                  << " and Y-axis: "
                  << scatterPlot->y.getColumnName()
                  << std::endl;

        // Ensure the DataSet is set
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }

        // Retrieve the X and Y column data from the DataSet
        const auto& xColumn = scatterPlot->x.getData(*dataSet);
        const auto& yColumn = scatterPlot->y.getData(*dataSet);

        // Match column types using std::visit since ColumnData is a std::variant
        std::visit(
            [&](const auto& xValues) {
                std::visit(
                    [&](const auto& yValues) {
                        // Ensure the two columns have the same number of rows
                        if (xValues.size() != yValues.size()) {
                            throw std::runtime_error("X and Y columns must have the same number of rows.");
                        }

                        // Iterate through the rows and print the X/Y pairs
                        for (size_t i = 0; i < xValues.size(); ++i) {
                            std::cout << "  (" << xValues[i] << ", " << yValues[i] << ")" << std::endl;
                        }
                    },
                    yColumn);
            },
            xColumn);
    }

    // Implement the getXRange function
    std::pair<double, double> getXRange() const override {
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }
        return getRange(getXColumn());
    }

    // Implement the getYRange function
    std::pair<double, double> getYRange() const override {
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }
        return getRange(getYColumn());
    }

    // Implement the XAxisRange accessor
    const AbstractRange& getXAxisRange() const override {
        return xAxisRange;
    }

    // Implement the YAxisRange accessor
    const AbstractRange& getYAxisRange() const override {
        return yAxisRange;
    }

protected:
    // Retrieve the X-axis column from the DataSet
    const ColumnData& getXColumn() const override {
        return scatterPlot->x.getData(*dataSet);
    }

    // Retrieve the Y-axis column from the DataSet
    const ColumnData& getYColumn() const override {
        return scatterPlot->y.getData(*dataSet);
    }

private:
    std::shared_ptr<ScatterPlot> scatterPlot; // The ScatterPlot model
    NumericRange xAxisRange;                  // X-axis range
    NumericRange yAxisRange;                  // Y-axis range
};
// Base class for all circular data-visualization renderers
class CircularDataVisualizationRenderer: public DataVisualizationRenderer {
public:
    virtual ~CircularDataVisualizationRenderer() = default;

};

// PieChartRenderer: Responsible for rendering the PieChart model
class PieChartRenderer : public CircularDataVisualizationRenderer {
public:
    explicit PieChartRenderer(std::shared_ptr<PieChart> pieChart)
        : pieChart(pieChart) {}

    void render() override {
        std::cout << "Rendering PieChart with category: "
                  << pieChart->category.getColumnName()
                  << " and response: "
                  << pieChart->response.getColumnName()
                  << std::endl;
    }

private:
    std::shared_ptr<PieChart> pieChart;
};

class DataVisualizationRendererFactory {
public:
    virtual ~DataVisualizationRendererFactory() = default;

    // Factory method to create the appropriate renderer
    virtual std::unique_ptr<DataVisualizationRenderer> createRenderer(std::shared_ptr<DataVisualization> model) const = 0;
};

class DataVisualizationRendererFactory1 : public DataVisualizationRendererFactory {
public:
    std::unique_ptr<DataVisualizationRenderer> createRenderer(std::shared_ptr<DataVisualization> model) const override {
        if (auto barChart = std::dynamic_pointer_cast<BarChart>(model)) {
            return std::make_unique<BarChartRenderer1>(barChart);
        } else if (auto lineChart = std::dynamic_pointer_cast<LineChart>(model)) {
            return std::make_unique<LineChartRenderer>(lineChart);
        } else if (auto scatterPlot = std::dynamic_pointer_cast<ScatterPlot>(model)) {
            return std::make_unique<ScatterPlotRenderer>(scatterPlot);
        } else if (auto pieChart = std::dynamic_pointer_cast<PieChart>(model)) {
            return std::make_unique<PieChartRenderer>(pieChart);
        } else {
            throw std::runtime_error("Unsupported DataVisualization type.");
        }
    }
};

class DataVisualizationRendererFactory2 : public DataVisualizationRendererFactory {
public:
    std::unique_ptr<DataVisualizationRenderer> createRenderer(std::shared_ptr<DataVisualization> model) const override {
        if (auto barChart = std::dynamic_pointer_cast<BarChart>(model)) {
            return std::make_unique<BarChartRenderer2>(barChart); // Example with BarChartRenderer2
        } else if (auto lineChart = std::dynamic_pointer_cast<LineChart>(model)) {
            return std::make_unique<LineChartRenderer>(lineChart);
        } else if (auto scatterPlot = std::dynamic_pointer_cast<ScatterPlot>(model)) {
            return std::make_unique<ScatterPlotRenderer>(scatterPlot);
        } else if (auto pieChart = std::dynamic_pointer_cast<PieChart>(model)) {
            return std::make_unique<PieChartRenderer>(pieChart);
        } else {
            throw std::runtime_error("Unsupported DataVisualization type.");
        }
    }
};

class DataVisualizationRendererFactorySingleton {
public:
    static DataVisualizationRendererFactorySingleton& getInstance();

    // Set the factory to either Factory1 or Factory2
    void setFactory(std::unique_ptr<DataVisualizationRendererFactory> factory);

    // Get the current factory
    const DataVisualizationRendererFactory& getFactory() const;

private:
    DataVisualizationRendererFactorySingleton(); // Private constructor for singleton
    ~DataVisualizationRendererFactorySingleton();

    // Hide the implementation details
    class Impl;
    std::unique_ptr<Impl> impl;
};

// Define the hidden implementation
class DataVisualizationRendererFactorySingleton::Impl {
public:
    std::unique_ptr<DataVisualizationRendererFactory> factory;

    Impl() {
        factory = std::make_unique<DataVisualizationRendererFactory1>(); // Default to Factory1
    }
};

// Singleton instance
DataVisualizationRendererFactorySingleton& DataVisualizationRendererFactorySingleton::getInstance() {
    static DataVisualizationRendererFactorySingleton instance;
    return instance;
}

// Constructor and Destructor
DataVisualizationRendererFactorySingleton::DataVisualizationRendererFactorySingleton()
    : impl(std::make_unique<Impl>()) {}

DataVisualizationRendererFactorySingleton::~DataVisualizationRendererFactorySingleton() = default;

// Set the factory
void DataVisualizationRendererFactorySingleton::setFactory(std::unique_ptr<DataVisualizationRendererFactory> factory) {
    impl->factory = std::move(factory);
}

// Get the current factory
const DataVisualizationRendererFactory& DataVisualizationRendererFactorySingleton::getFactory() const {
    return *(impl->factory);
}

class AbstractLayoutRenderer : public DataVisualizationRenderer {
public:
    virtual ~AbstractLayoutRenderer() = default;

    // Pure virtual function to render the layout
    virtual void render() override = 0;

    // Pure virtual function to layout visualizations
    virtual void layoutVisualizations(const std::vector<std::shared_ptr<DataVisualization>>& visualizations) = 0;

    // Public layout function that invokes layoutVisualizations
    void layout() {
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }

        // Ensure the layout has visualizations to process
        const auto& visualizations = getVisualizations();
        if (visualizations.empty()) {
            std::cout << "Warning: No visualizations are associated with this layout." << std::endl;
            return;
        }

        // Delegate to the layoutVisualizations function
        layoutVisualizations(visualizations);
    }

protected:
    // Pure virtual function to get the visualizations from the layout
    virtual const std::vector<std::shared_ptr<DataVisualization>>& getVisualizations() const = 0;

    // Helper function to render individual visualizations
    void renderVisualizations(const std::vector<std::shared_ptr<DataVisualization>>& visualizations) {
        // Ensure the DataSet is set before attempting to render
        if (!dataSet) {
            throw std::runtime_error("No DataSet is associated with this renderer.");
        }

        // Acquire the current renderer factory from the singleton
        const auto& factory = DataVisualizationRendererFactorySingleton::getInstance().getFactory();

        for (const auto& visualization : visualizations) {
            if (!visualization) {
                throw std::runtime_error("Encountered a null visualization during rendering.");
            }

            // Create a renderer for each visualization
            auto renderer = factory.createRenderer(visualization);
            renderer->setDataSet(dataSet); // Pass the shared DataSet to the renderer
            renderer->render();           // Delegate rendering to the visualization renderer
        }
    }
};

class LayoutXYRenderer : public AbstractLayoutRenderer {
public:
    // Constructor takes a shared pointer to LayoutXY
    explicit LayoutXYRenderer(const std::shared_ptr<LayoutXY>& layout)
        : layout(layout),
          xDataRange(std::make_pair(std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest())),
          yDataRange(std::make_pair(std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest())) {}

    // Render function
    void render() override {
        if (!layout) {
            throw std::runtime_error("No LayoutXY is associated with this renderer.");
        }

        // Render all XYDataVisualizations in the layout
        std::cout << "Rendering LayoutXY:" << std::endl;
        renderVisualizations(layout->getVisualizations());
    }

    // Implement the layoutVisualizations function
    void layoutVisualizations(const std::vector<std::shared_ptr<DataVisualization>>& visualizations) override {
        // Reset the data ranges to initial empty ranges
        xDataRange = std::make_pair(std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest());
        yDataRange = std::make_pair(std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest());

        // Get the renderer factory singleton instance
        const auto& factory = DataVisualizationRendererFactorySingleton::getInstance().getFactory();

        // Traverse all visualizations to compute combined X and Y ranges
        for (const auto& visualization : visualizations) {
            if (!visualization) {
                throw std::runtime_error("Encountered a null visualization in LayoutXYRenderer.");
            }

            // Create a renderer for the visualization
            auto renderer = factory.createRenderer(visualization);
            if (!renderer) {
                throw std::runtime_error("Failed to create a renderer for a visualization in LayoutXYRenderer.");
            }

            // Ensure the renderer is of type XYDataVisualizationRenderer
            auto xyRenderer = dynamic_cast<XYDataVisualizationRenderer*>(renderer.get());
            if (!xyRenderer) {
                throw std::runtime_error("Non-XY visualization encountered in LayoutXYRenderer.");
            }

            // Get the X and Y ranges of the renderer
            auto xRange = xyRenderer->getXRange();
            auto yRange = xyRenderer->getYRange();

            // Update the overall X range
            xDataRange.first = std::min(xDataRange.first, xRange.first);
            xDataRange.second = std::max(xDataRange.second, xRange.second);

            // Update the overall Y range
            yDataRange.first = std::min(yDataRange.first, yRange.first);
            yDataRange.second = std::max(yDataRange.second, yRange.second);
        }

        // Output the calculated data ranges for debugging
        std::cout << "LayoutXYRenderer: X Data Range = [" << xDataRange.first << ", " << xDataRange.second << "]" << std::endl;
        std::cout << "LayoutXYRenderer: Y Data Range = [" << yDataRange.first << ", " << yDataRange.second << "]" << std::endl;
    }

protected:
    // Retrieve the visualizations from the layout
    const std::vector<std::shared_ptr<DataVisualization>>& getVisualizations() const override {
        return layout->getVisualizations();
    }

private:
    std::shared_ptr<LayoutXY> layout;                       // The LayoutXY to render
    std::pair<double, double> xDataRange;                   // Combined X data range
    std::pair<double, double> yDataRange;                   // Combined Y data range
};

class LayoutCircularRenderer : public AbstractLayoutRenderer {
public:
    // Constructor takes a shared pointer to LayoutCircular
    explicit LayoutCircularRenderer(std::shared_ptr<LayoutCircular> layout)
        : layout(std::move(layout)) {}

    // Render function
    void render() override {
        if (!layout) {
            throw std::runtime_error("No LayoutCircular is associated with this renderer.");
        }

        // Render all CircularDataVisualizations in the layout
        std::cout << "Rendering LayoutCircular:" << std::endl;
        renderVisualizations(layout->getVisualizations());
    }

    // Implement the layoutVisualizations function (empty stub)
    void layoutVisualizations(const std::vector<std::shared_ptr<DataVisualization>>& visualizations) override {
        // Empty stub for layout logic
        std::cout << "LayoutCircularRenderer: layoutVisualizations() called." << std::endl;

        // For now, this function does nothing. Extend this later to handle
        // layout-specific logic for circular visualizations like PieChart.
    }

protected:
    // Retrieve the visualizations from the layout
    const std::vector<std::shared_ptr<DataVisualization>>& getVisualizations() const override {
        return layout->getVisualizations();
    }

private:
    std::shared_ptr<LayoutCircular> layout; // The LayoutCircular to render
};

class GraphRenderer {
public:
    // Constructor takes a shared pointer to a Graph
    explicit GraphRenderer(std::shared_ptr<Graph> graph)
        : graph(std::move(graph)) {}

    // Render all DataVisualizations in the Graph
    void render() {
        auto layout = graph->getLayout(); // Get the Layout from the Graph
        auto dataSet = graph->getDataSet(); // Get the DataSet from the Graph

        // Check if the layout is valid
        if (!layout) {
            std::cerr << "Warning: No layout is associated with the graph. Rendering skipped." << std::endl;
            return;
        }

        // Check if the dataset is valid
        if (!dataSet) {
            std::cerr << "Warning: No DataSet is associated with the graph. Rendering skipped." << std::endl;
            return;
        }

        // Create the appropriate layout renderer based on the layout type
        std::unique_ptr<AbstractLayoutRenderer> layoutRenderer;

        if (auto layoutXY = std::dynamic_pointer_cast<LayoutXY>(layout)) {
            layoutRenderer = std::make_unique<LayoutXYRenderer>(layoutXY);
        } else if (auto layoutCircular = std::dynamic_pointer_cast<LayoutCircular>(layout)) {
            layoutRenderer = std::make_unique<LayoutCircularRenderer>(layoutCircular);
        } else {
            std::cerr << "Warning: Unsupported layout type in Graph. Rendering skipped." << std::endl;
            return;
        }

        // Set the DataSet for the layout renderer
        layoutRenderer->setDataSet(dataSet);

        // Delegate the rendering to the layout renderer
        layoutRenderer->render();
    }

private:
    std::shared_ptr<Graph> graph; // The Graph to render
};

int main() {
    // Create a DataSet with mock data
    const auto &dataSet = make_shared<DataSet>();
    dataSet->addColumn("Months", std::vector<std::string>{"January", "February", "March"});
    dataSet->addColumn("Revenue", std::vector<double>{1000.0, 1200.0, 1100.0});
    dataSet->addColumn("Profit", std::vector<double>{200.0, 300.0, 250.0});
    dataSet->addColumn("XValues", std::vector<double>{1.0, 2.0, 3.0});
    dataSet->addColumn("YValues", std::vector<double>{4.0, 5.0, 6.0});
    dataSet->addColumn("Categories", std::vector<std::string>{"Apples", "Oranges", "Bananas"});
    dataSet->addColumn("Sales", std::vector<double>{300.0, 400.0, 350.0});

    // ---------------------------
    // First Graph: Composite Graph
    // ---------------------------

    // Create a composite Graph
    auto compositeGraph = std::make_shared<Graph>();
    compositeGraph->setDataSet(dataSet);

    // Create a LayoutXY
    auto layoutXY = std::make_shared<LayoutXY>();

    // Create and add a BarChart
    auto barChart = std::make_shared<BarChart>();
    barChart->category.setColumnName("Months");
    barChart->response.setColumnName("Revenue");
    layoutXY->addVisualization(barChart);

    // Create and add a LineChart
    auto lineChart = std::make_shared<LineChart>();
    lineChart->category.setColumnName("Months");
    lineChart->response.setColumnName("Profit");
    layoutXY->addVisualization(lineChart);

    // Create and add a ScatterPlot
    auto scatterPlot = std::make_shared<ScatterPlot>();
    scatterPlot->x.setColumnName("XValues");
    scatterPlot->y.setColumnName("YValues");
    layoutXY->addVisualization(scatterPlot);

    // Assign the LayoutXY to the composite Graph
    compositeGraph->setLayout(layoutXY);

    // ---------------------------
    // Second Graph: PieChart Only
    // ---------------------------

    // Create a Graph
    auto pieChartGraph = std::make_shared<Graph>();
    pieChartGraph->setDataSet(dataSet);

    // Create a LayoutCircular for the PieChart Graph
    auto layoutCircular = std::make_shared<LayoutCircular>();

    // Create a PieChart and assign its DataRoles
    auto pieChart = std::make_shared<PieChart>();
    pieChart->category.setColumnName("Categories");
    pieChart->response.setColumnName("Sales");

    // Add the PieChart to the LayoutCircular
    layoutCircular->addVisualization(pieChart);

    // Assign the LayoutCircular to the PieChart Graph
    pieChartGraph->setLayout(layoutCircular);


    // Create a GraphRenderer
    const auto & compositeGraphRenderer = make_unique<GraphRenderer>(compositeGraph);
    compositeGraphRenderer->render();

    // Create a GraphRenderer
    const auto & pieChartGraphRenderer = make_unique<GraphRenderer>(pieChartGraph);
    pieChartGraphRenderer->render();
   
    // Switch to DataVisualizationRendererFactory2
    auto& singleton = DataVisualizationRendererFactorySingleton::getInstance();
    singleton.setFactory(std::make_unique<DataVisualizationRendererFactory2>());
  
    std::cout << std::endl << "Rerender using a different set of renderers" << std::endl << std::endl;
    compositeGraphRenderer->render();
  
  // error testing
{
    // Create a composite Graph
    auto errorGraph = std::make_shared<Graph>();

    // Create a GraphRenderer
    const auto & errorGraphRenderer = make_unique<GraphRenderer>(errorGraph);
    errorGraphRenderer->render();

    // Create a LayoutXY
    auto errorLayoutXY = std::make_shared<LayoutXY>();
    // Assign the LayoutXY to the composite Graph
    errorGraph->setLayout(layoutXY);
    errorGraphRenderer->render();

    // Create and add a BarChart
    auto errorBarChart = std::make_shared<BarChart>();
    errorBarChart->category.setColumnName("Months");
    errorBarChart->response.setColumnName("Revenue");
    errorLayoutXY->addVisualization(barChart);

    errorGraph->setDataSet(dataSet);
    errorGraphRenderer->render();

}

    return 0;
}