#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <Eigen/Dense>

namespace {

struct YieldCurve {
    std::vector<std::string> maturities;
    Eigen::MatrixXd yields;
};

std::vector<std::string> split_csv(const std::string& line) {
    std::vector<std::string> fields;
    std::istringstream input(line);
    for (std::string field; std::getline(input, field, ',');) {
        fields.push_back(field);
    }
    if (line.ends_with(',')) {
        fields.emplace_back();
    }
    return fields;
}

YieldCurve read_yields(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) {
        throw std::runtime_error("Cannot open " + filename);
    }

    std::string line;
    if (!std::getline(file, line)) {
        throw std::runtime_error("The input CSV is empty");
    }
    if (line.ends_with('\r')) {
        line.pop_back();
    }
    const auto headers = split_csv(line);
    if (headers.size() < 4 || headers.front() != "Date") {
        throw std::runtime_error("Expected Date and at least three maturity columns");
    }
    std::vector<std::string> maturities(headers.begin() + 1, headers.end());
    const std::set<std::string> unique_maturities(maturities.begin(), maturities.end());
    if (unique_maturities.contains("") || unique_maturities.size() != maturities.size()) {
        throw std::runtime_error("Maturity names must be nonempty and unique");
    }

    std::vector<double> values;
    std::string previous_date;
    std::size_t row_number = 1;
    while (std::getline(file, line)) {
        ++row_number;
        if (line.ends_with('\r')) {
            line.pop_back();
        }
        const auto row = split_csv(line);
        if (row.size() != headers.size()) {
            throw std::runtime_error("Wrong number of fields on line " + std::to_string(row_number));
        }
        const auto& date = row.front();
        if (date.size() != 10 || date[4] != '-' || date[7] != '-' || date <= previous_date) {
            throw std::runtime_error("Dates must be ascending ISO dates on line " + std::to_string(row_number));
        }
        previous_date = date;
        for (std::size_t column = 1; column < row.size(); ++column) {
            const auto& field = row[column];
            std::size_t consumed = 0;
            double yield = 0;
            try {
                yield = std::stod(field, &consumed);
            } catch (const std::logic_error&) {
                throw std::runtime_error("Invalid yield on line " + std::to_string(row_number));
            }
            if (!std::isfinite(yield) || consumed != field.size()) {
                throw std::runtime_error("Invalid yield on line " + std::to_string(row_number));
            }
            values.push_back(yield);
        }
    }

    const auto columns = static_cast<Eigen::Index>(maturities.size());
    const auto rows = static_cast<Eigen::Index>(values.size() / maturities.size());
    if (rows < 3) {
        throw std::runtime_error("Need at least three yield observations");
    }
    using RowMajorMatrix = Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;
    const Eigen::Map<const RowMajorMatrix> matrix(values.data(), rows, columns);
    return {maturities, Eigen::MatrixXd(matrix)};
}

void print_pca(const YieldCurve& curve) {
    const Eigen::Index number_of_changes = curve.yields.rows() - 1;
    const Eigen::MatrixXd changes = 100.0 *
        (curve.yields.bottomRows(number_of_changes) - curve.yields.topRows(number_of_changes));
    const Eigen::MatrixXd centered = changes.rowwise() - changes.colwise().mean();
    const double degrees_of_freedom = static_cast<double>(number_of_changes - 1);
    const Eigen::MatrixXd covariance = centered.transpose() * centered / degrees_of_freedom;

    const Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> eigen(covariance);
    const Eigen::JacobiSVD<Eigen::MatrixXd> svd(centered);
    if (eigen.info() != Eigen::Success || svd.info() != Eigen::Success) {
        throw std::runtime_error("PCA decomposition failed");
    }
    const Eigen::VectorXd variances = eigen.eigenvalues().reverse().cwiseMax(0.0);
    const double total_variance = variances.sum();
    if (total_variance <= 0) {
        throw std::runtime_error("Yield changes have zero variance");
    }
    for (Eigen::Index index = 0; index < variances.size(); ++index) {
        const double svd_variance = index < svd.singularValues().size()
            ? std::pow(svd.singularValues()(index), 2) / degrees_of_freedom : 0.0;
        if (std::abs(variances(index) - svd_variance) >
            1e-10 * std::max(1.0, variances(0))) {
            throw std::runtime_error("SVD and covariance eigenvalues disagree");
        }
    }
    Eigen::MatrixXd loadings = eigen.eigenvectors().rowwise().reverse().leftCols(3);
    for (Eigen::Index column = 0; column < loadings.cols(); ++column) {
        Eigen::Index largest = 0;
        loadings.col(column).cwiseAbs().maxCoeff(&largest);
        if (loadings(largest, column) < 0) {
            loadings.col(column) *= -1;
        }
    }

    std::cout << "Yield observations: " << curve.yields.rows()
              << " across " << curve.yields.cols() << " maturities\n"
              << "Yield-change observations: " << number_of_changes << '\n'
              << "Covariance and SVD checks agree.\n\n"
              << std::fixed << std::setprecision(6)
              << "Component,Variance (bp^2),Share (%)\n";
    for (Eigen::Index index = 0; index < variances.size(); ++index) {
        std::cout << index + 1 << ',' << variances(index) << ','
                  << 100.0 * variances(index) / total_variance << '\n';
    }

    std::cout << "\nMaturity,PC1,PC2,PC3\n";
    for (Eigen::Index row = 0; row < loadings.rows(); ++row) {
        std::cout << curve.maturities[static_cast<std::size_t>(row)] << ','
                  << loadings(row, 0) << ',' << loadings(row, 1) << ',' << loadings(row, 2) << '\n';
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: treasury_pca <yield-curve.csv>\n";
        return 1;
    }
    try {
        print_pca(read_yields(argv[1]));
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
