# Quant Finance Lab

Six projects adapted from my coursework at Fordham and Santa Clara. Each project starts with a market question, shows how I tested it, and explains what the result can tell us.

| Project | Question | Example data |
| --- | --- | --- |
| [Mortgage prepayments](mortgage-prepayment.ipynb) | How does faster prepayment change the price and weighted-average life of a mortgage pool? | Hypothetical mortgage pool |
| [Futures options volatility](futures-options-volatility.ipynb) | How does implied volatility vary by strike and expiry, and how does the smile move when the forward changes? | Synthetic quotes |
| [Order-book execution](order-book-execution.ipynb) | How do time slicing and participation limits affect fills and cost relative to the midpoint? | Synthetic order book, with an optional LOBSTER replay |
| [Structural credit risk](structural-credit-risk.ipynb) | How do leverage and equity volatility affect model-implied default probability? | Four fictional issuers with dated financial reports |
| [U.S.–China import forecasting](us-china-import-forecast.qmd) | How well do seasonal forecasts from December 2023 track subsequent monthly imports? | U.S. Census Bureau data via FRED |
| [Treasury yield-curve PCA](treasury-pca/) | How much of the movement across Treasury maturities can three components explain? | Federal Reserve H.15 via FRED |

### Trade forecasting result

On the January 2024 to March 2026 holdout, seasonal ARIMA had an RMSE of $8.83 billion versus $10.82 billion for ETS. The chart shows how far both models missed the later drop.

![Actual U.S. imports from China and two forecasts from December 2023](figures/imports-holdout.png)

## Run the notebooks

Tested with Python 3.14.7. Start JupyterLab from the repository root and select **Run All Cells** in each notebook.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python -m jupyter lab
```

The volatility notebook also accepts a CSV path through `FUTURES_OPTION_QUOTES`. Use the columns `snap_date`, `month_label`, `tau`, `fwd_price`, `strike`, `otype` (`C` or `P`), `bid`, and `ask`. For the order-book replay, the notebook describes how to point `LOBSTER_DATA_DIR` at separately downloaded [sample data](https://php.lobsterdata.com/info/DataSamples.php).

## Render the trade forecast

With R and Quarto installed, run these commands from the repository root.

```sh
Rscript -e 'install.packages(c("dplyr", "tibble", "tsibble", "fable", "fabletools", "feasts", "ggplot2", "knitr", "rmarkdown"), repos="https://cloud.r-project.org")'
quarto render us-china-import-forecast.qmd
```

The included monthly snapshot is from [FRED series IMPCH](https://fred.stlouisfed.org/series/IMPCH/). The data cover January 2005 through March 2026.
