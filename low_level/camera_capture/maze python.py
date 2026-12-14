import heapq
import cv2
import numpy as np


def astar(grid, start, goal):
    rows, cols = grid.shape
    open_set = [(0, start)]
    came_from = {}
    g_score = {start: 0}

    def heuristic(a, b):
        return abs(a[0] - b[0]) + abs(a[1] - b[1])

    while open_set:
        _, current = heapq.heappop(open_set)
        if current == goal:
            path = []
            while current in came_from:
                path.append(current)
                current = came_from[current]
            path.append(start)
            return path[::-1]

        for dr, dc in [(-1, 0), (1, 0), (0, -1), (0, 1)]:
            nr, nc = current[0] + dr, current[1] + dc
            neighbor = (nr, nc)
            if 0 <= nr < rows and 0 <= nc < cols and grid[nr, nc] == 0:
                tentative_g = g_score[current] + 1
                if tentative_g < g_score.get(neighbor, float("inf")):
                    came_from[neighbor] = current
                    g_score[neighbor] = tentative_g
                    f_score = tentative_g + heuristic(neighbor, goal)
                    heapq.heappush(open_set, (f_score, neighbor))
    return []


def frame_to_grid(gray, cell_size=16):
    h, w = gray.shape
    grid_h, grid_w = h // cell_size, w // cell_size
    trimmed = gray[: grid_h * cell_size, : grid_w * cell_size]
    # متوسط الإضاءة لكل خلية: لو داكن (خط/حائط) نعتبره 1، ولو فاتح (أرضية/ممر) نعتبره 0
    blocks = trimmed.reshape(grid_h, cell_size, grid_w, cell_size).mean(axis=(1, 3))
    _, binary = cv2.threshold(blocks.astype(np.uint8), 110, 1, cv2.THRESH_BINARY_INV)
    return binary, cell_size


cap = cv2.VideoCapture(0)
cell_size = 16

while True:
    ret, frame = cap.read()
    if not ret:
        break

    frame = cv2.resize(frame, (480, 360))
    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    blur = cv2.GaussianBlur(gray, (5, 5), 0)

    grid, cs = frame_to_grid(blur, cell_size=cell_size)
    gh, gw = grid.shape

    start = (1, 1)
    goal = (gh - 2, gw - 2)
    grid[start] = 0
    grid[goal] = 0

    path = astar(grid, start, goal)

    if path:
        pts = np.array(
            [[c * cs + cs // 2, r * cs + cs // 2] for r, c in path],
            dtype=np.int32,
        )
        cv2.polylines(frame, [pts], isClosed=False, color=(0, 255, 0), thickness=2)

    cv2.circle(frame, (start[1] * cs + cs // 2, start[0] * cs + cs // 2), 5, (255, 0, 0), -1)
    cv2.circle(frame, (goal[1] * cs + cs // 2, goal[0] * cs + cs // 2), 5, (0, 0, 255), -1)

    cv2.imshow("Maze Path Overlay", frame)
    if cv2.waitKey(1) & 0xFF == ord("q"):
        break

cap.release()
cv2.destroyAllWindows()
