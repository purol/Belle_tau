#!/usr/bin/env python3

import numpy as np
import pandas as pd
import seaborn as sns
import matplotlib.pyplot as plt
from sklearn.decomposition import PCA

import argparse

# Function to plot and save correlation matrices
def save_correlation_matrix(corr_matrix, filename):
    labels = [r"$A_{1}$", r"$B_{1}$", r"$C_{1}$", r"$D_{1}$",
              r"$A_{2}$", r"$B_{2}$", r"$C_{2}$", r"$D_{2}$"]

    plt.figure(figsize=(6, 5))
    ax = sns.heatmap(corr_matrix, annot=True, cmap='viridis', fmt=".2f", linewidths=0.5, vmin=-1.0, vmax=1.0,
                     xticklabels=labels, yticklabels=labels, annot_kws={"size": 14})
    plt.xticks(rotation=0, fontsize=15)
    plt.yticks(rotation=0, fontsize=15)
    ax.collections[0].colorbar.ax.tick_params(labelsize=14)
    plt.savefig(filename + ".png", dpi=300, bbox_inches='tight')  # Save as PNG
    plt.savefig(filename + ".pdf", bbox_inches='tight')  # Save as PDF
    plt.close()  # Close the figure to free memory

def covariance_to_correlation(cov_matrix):
    std_devs = np.sqrt(np.diag(cov_matrix))  # Get standard deviations
    denominator = np.outer(std_devs, std_devs)
    # Empty or constant control bins have no variance and no defined correlation.
    correlation_matrix = np.divide(cov_matrix, denominator, out=np.zeros_like(cov_matrix), where=denominator > 0)
    return correlation_matrix

parser = argparse.ArgumentParser()
parser.add_argument('--input_file', required=True, type=str, help='input path + input file name')
parser.add_argument('--output_file', required=True, type=str, help='output path + output file name')
parser.add_argument("--half_only", action="store_true", help="Analyze half of the first columns")
args = parser.parse_args()

# Load CSV file
df = pd.read_csv(args.input_file, header=None)  # No header in your data
num_samples, num_features = df.shape

# If there is half only flag, analyze half of them only
if args.half_only:
    num_features = num_features // 2
    df = df.iloc[:, :num_features]

# Compute correlation matrix before PCA
corr_before = df.corr().fillna(0.0)
cov_before = df.cov()

# Apply PCA without standardization
pca = PCA()
X_pca = pca.fit_transform(df)

# select the num of dim
cumsum = np.cumsum(pca.explained_variance_ratio_)
dim = np.argmax(cumsum >= 0.98) + 1 if np.sum(pca.explained_variance_) > 0 else 0
print(dim, "components are selected")

# Eigenvalues (variance explained by each principal component)
eigenvalues = pca.explained_variance_

# Eigenvectors (principal component directions)
eigenvectors = pca.components_

# Select only the first `dim` components
eigenvalues_selected = eigenvalues[:dim]
eigenvectors_selected = eigenvectors[:dim, :]

# Construct diagonal matrix of selected eigenvalues
Lambda_selected = np.diag(eigenvalues_selected)

# Reconstruct matrix
cov_after = eigenvectors_selected.T @ Lambda_selected @ eigenvectors_selected
corr_after = covariance_to_correlation(cov_after)

# Save correlation matrices as PNG and PDF
save_correlation_matrix(corr_before, args.output_file + "_corr_before_pca")
save_correlation_matrix(corr_after, args.output_file + "_corr_after_pca")

# Print explained variance ratio
print("Explained Variance Ratio:", pca.explained_variance_ratio_)

print("Saved correlation matrices as PNG and PDF")

print(eigenvalues_selected)
print(eigenvectors_selected)

# get remaining component
cov_diff = cov_before - cov_after
print("cov diff:", cov_diff)

# save in file
with open(args.output_file, "w") as file:
    file.write("%d,%d\n" % (num_features, dim))
    for i in range(dim):
        file.write("%.17g\n" % np.sqrt(eigenvalues_selected[i]))
        for j in range(num_features):
            file.write("%.17g\n" % eigenvectors_selected[i][j])

with open(args.output_file + "_remain", "w") as file:
    file.write("%d\n" % (num_features))
    for i in range(num_features):
        if (cov_diff[i][i] > 0):
            file.write("%.17g\n" % np.sqrt(cov_diff[i][i]))
        else:
            file.write("0.0\n")
        
