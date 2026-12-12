import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection

def main():
    fig, ax = plt.subplots()

    labels = []
    xs = []
    ys = []
    segments = []

    neighbor_map = {}
    position_map = {}

    with open("test.txt", 'r') as f:
        for line in f:
            node_id, x, y, *neighbors = (int(e) for e in line.split())

            labels.append(node_id)
            xs.append(x)
            ys.append(y)

            neighbor_map[node_id] = list(neighbors)
            position_map[node_id] = (x, y)


    for node, neighbors in neighbor_map.items():
        for neighbor in neighbors:
            assert(neighbor in position_map)
            segments.append((position_map[node], position_map[neighbor]))

    ax.add_collection(LineCollection(segments, colors="gray", linewidths=1))
    ax.scatter(xs, ys)

    plt.show()


if __name__ == "__main__":
    main()
