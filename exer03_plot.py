import numpy as np
import matplotlib.pyplot as plt

elevation_map = np.loadtxt("exer03_out03.csv", delimiter=",")

print(elevation_map.shape)
print(elevation_map)

x = np.arange(20)
y = np.arange(20)

X, Y = np.meshgrid(x, y)

fig = plt.figure(figsize=(12, 9))
ax = fig.add_subplot(111, projection="3d")

surface = ax.plot_surface(
    X, Y, elevation_map,
    cmap="terrain",
    edgecolor="none"
)

ax.set_xlabel("X")
ax.set_ylabel("Y")
ax.set_zlabel("Elevation")
ax.set_title("exer03_fig03 (mu=3000, sigma=3000, L=0.5)")

fig.colorbar(surface, ax=ax, label="Elevation", shrink=0.6)

plt.savefig("exer03_fig03.png", dpi=300, bbox_inches="tight")

plt.show()