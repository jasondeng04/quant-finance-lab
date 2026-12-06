# Treasury yield-curve PCA

The first three principal components explain **92.07%** of the variation in yield changes across ten Treasury maturities from July 2001 through October 2025. The loadings show a broad level move, a slope move across the short and long ends, and a curvature move concentrated in the middle.

![First three Treasury yield-curve components by maturity](loadings.png)

| Component | Share of sample variance |
| --- | ---: |
| PC1 · Level | 66.99% |
| PC2 · Slope | 17.60% |
| PC3 · Curvature | 7.47% |

The C++ program computes sample covariance from 6,048 observations of yield changes in basis points. It checks the eigenvalues against the squared singular values divided by the sample covariance denominator. The [companion notebook](treasury-yield-pca.ipynb) independently reproduces the calculation in NumPy and plots the loadings.

## Build and run

Requires a C++20 compiler, CMake 3.20 or later, and Eigen 3 or later. From the repository root:

```sh
cmake -S treasury-pca -B build/treasury-pca -DCMAKE_BUILD_TYPE=Release
cmake --build build/treasury-pca
./build/treasury-pca/treasury_pca treasury-pca/treasury-yields.csv
```

The program prints the variance and explained share of every component, followed by the loadings of the first three components. The input format is a `Date` column with ascending ISO dates, followed by maturity columns with yields in percent. For the notebook, use the repository's Python environment and run all cells in JupyterLab.

## Data and method

The included snapshot matches the HW11 analysis sample of 6,049 complete observations. The data are the Federal Reserve's [H.15 constant-maturity rates](https://www.federalreserve.gov/releases/h15/), downloaded from [FRED](https://fred.stlouisfed.org/graph/fredgraph.csv?id=DGS1MO,DGS3MO,DGS6MO,DGS1,DGS2,DGS3,DGS5,DGS7,DGS10,DGS30). Differences are between consecutive available complete observations, so some differences span more than one calendar day.

Adapted from the Treasury-rate PCA exercise in Fordham's C++ for Quantitative Finance coursework.
