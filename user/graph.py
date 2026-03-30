#!/usr/bin/env python3

import matplotlib.pyplot as plt
import pandas as pd

# graph matrix multiplication times
mult_df = pd.read_csv("./matrix_times.csv")
mult_demand_df = mult_df[mult_df["PAGING_TYPE"] == "D"]
mult_non_demand_df = mult_df[mult_df["PAGING_TYPE"] == "N"]

x = mult_demand_df["SIZE"]
y = mult_demand_df["MEAN"]
e = mult_demand_df["STDDEV"]
plt.errorbar(x,y,e, linestyle="None", marker="^", label="Demand Paging")

x = mult_non_demand_df["SIZE"]
y = mult_non_demand_df["MEAN"]
e = mult_non_demand_df["STDDEV"]
plt.errorbar(x,y,e, linestyle="None", marker="^", label="Pre-paging")

plt.yscale("log")
plt.xlabel("Matrix Size")
plt.ylabel("Matrix Multiplication Running Time")
plt.title("Matrix Mult. Running Time Vs. Matrix Size")
plt.legend()

plt.savefig("./matrix_graph.png")
plt.show()

# graph mmap times
mmap_df = pd.read_csv("./mmap_times.csv")
mmap_demand_df = mmap_df[mmap_df["PAGING_TYPE"] == "D"]
mmap_non_demand_df = mmap_df[mmap_df["PAGING_TYPE"] == "N"]

x = mmap_demand_df["SIZE"]
y = mmap_demand_df["MEAN"]
e = mmap_demand_df["STDDEV"]
plt.errorbar(x,y,e, linestyle="None", marker="^", label="Demand Paging")

x = mmap_non_demand_df["SIZE"]
y = mmap_non_demand_df["MEAN"]
e = mmap_non_demand_df["STDDEV"]
plt.errorbar(x,y,e, linestyle="None", marker="^", label="Pre-paging")

plt.yscale("log")
plt.xlabel("Matrix Size")
plt.ylabel("mmap_malloc() Running Time x3")
plt.title("mmap_malloc() Running Time Vs. Matrix Size")
plt.legend()

plt.savefig("./mmap_graph.png")
plt.show()

# graph mmap + matrix mult. times

x = mmap_demand_df["SIZE"]
y = mmap_demand_df["MEAN"] + mult_demand_df["MEAN"]
e = (mmap_demand_df["STDDEV"]**2 + mult_demand_df["STDDEV"]**2)**0.5
plt.errorbar(x,y,e, linestyle="None", marker="^", label="Demand Paging")

x = mmap_non_demand_df["SIZE"]
y = mmap_non_demand_df["MEAN"] + mult_non_demand_df["MEAN"]
e = (mmap_non_demand_df["STDDEV"]**2 + mult_non_demand_df["STDDEV"]**2)**0.5
plt.errorbar(x,y,e, linestyle="None", marker="^", label="Non_Demand Paging")

plt.yscale("log")
plt.xlabel("Matrix Size")
plt.ylabel("Total Running Time")
plt.title("Total Running Time Vs. Matrix Size")
plt.legend()

plt.savefig("./total_graph.png")
plt.show()
