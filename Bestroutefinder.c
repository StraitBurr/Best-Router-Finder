#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <float.h>

#define MAX_LOCATIONS 20
#define NAME_LEN 50
#define INF FLT_MAX
#define MAX_PATHS 500

typedef struct Edge {
    int to;
    float time;
    float fare;
    char transport_mode[20];
    struct Edge* next;
} Edge;

typedef struct {
    int path[MAX_LOCATIONS];
    int path_length;
    float total_time;
    float total_fare;
    char route_description[1000];
} PathResult;

char locations[MAX_LOCATIONS][NAME_LEN] = {
    "Koramangala",
    "Whitefield", 
    "Banashankari",
    "JP Nagar",
    "Majestic",
    "Malleshwaram",
    "Krishnarajapura",
    "HSR",
    "Indiranagar"
};

int location_count = 9;
Edge* graph[MAX_LOCATIONS]; // Adjacency list representation

char unique_paths[MAX_PATHS][1000];
int unique_path_count = 0;

int get_location_index(const char* name) {
    for (int i = 0; i < location_count; i++) {
        if (strcmp(locations[i], name) == 0) return i;
    }
    return -1;
}

void add_edge(int from, int to, float time, float fare, const char* mode) {
    Edge* new_edge = (Edge*)malloc(sizeof(Edge));
    new_edge->to = to;
    new_edge->time = time;
    new_edge->fare = fare;
    strcpy(new_edge->transport_mode, mode);
    new_edge->next = graph[from];
    graph[from] = new_edge;

    Edge* reverse_edge = (Edge*)malloc(sizeof(Edge));
    reverse_edge->to = from;
    reverse_edge->time = time;
    reverse_edge->fare = fare;
    strcpy(reverse_edge->transport_mode, mode);
    reverse_edge->next = graph[to];
    graph[to] = reverse_edge;
}

void load_routes(const char* filename) {
    for (int i = 0; i < MAX_LOCATIONS; i++) {
        graph[i] = NULL;
    }

    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("Error opening routes.txt");
        exit(1);
    }

    char line[1000];
    int routes_loaded = 0;

    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '\n' || line[0] == '#') continue;

        int from_idx, to_idx;
        char mode[20];
        float time, fare;

        if (sscanf(line, "%d;%d;%[^;];%f;%f", &from_idx, &to_idx, mode, &time, &fare) == 5) {
            if (from_idx >= 0 && from_idx < location_count && to_idx >= 0 && to_idx < location_count) {
                add_edge(from_idx, to_idx, time, fare, mode);
                routes_loaded++;
            }
        }
    }
    fclose(file);
    printf("Loaded %d routes successfully.\n", routes_loaded);
}

int find_min_distance_vertex(float dist[], int visited[], int n) {
    float min = INF;
    int min_index = -1;

    for (int v = 0; v < n; v++) {
        if (!visited[v] && dist[v] < min) {
            min = dist[v];
            min_index = v;
        }
    }
    return min_index;
}

PathResult dijkstra(int src, int dest, int optimize_for_time) {
    float dist[MAX_LOCATIONS];
    int visited[MAX_LOCATIONS];
    int parent[MAX_LOCATIONS];

    PathResult result;
    result.path_length = 0;
    result.total_time = INF;
    result.total_fare = INF;
    strcpy(result.route_description, "No route found");

    for (int i = 0; i < location_count; i++) {
        dist[i] = INF;
        visited[i] = 0;
        parent[i] = -1;
    }

    dist[src] = 0;

    for (int count = 0; count < location_count - 1; count++) {
        int u = find_min_distance_vertex(dist, visited, location_count);
        if (u == -1) break;

        visited[u] = 1;

        Edge* edge = graph[u];
        while (edge != NULL) {
            int v = edge->to;
            float weight = optimize_for_time ? edge->time : edge->fare;

            if (!visited[v] && dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                parent[v] = u;
            }
            edge = edge->next;
        }
    }

    if (dist[dest] == INF) {
        return result;
    }

    int path[MAX_LOCATIONS];
    int path_len = 0;
    int current = dest;

    while (current != -1) {
        path[path_len++] = current;
        current = parent[current];
    }

    for (int i = 0; i < path_len; i++) {
        result.path[i] = path[path_len - 1 - i];
    }
    result.path_length = path_len;

    result.total_time = 0;
    result.total_fare = 0;
    strcpy(result.route_description, "");

    for (int i = 0; i < path_len - 1; i++) {
        int from = result.path[i];
        int to = result.path[i + 1];

        Edge* edge = graph[from];
        while (edge && edge->to != to) {
            edge = edge->next;
        }

        if (edge) {
            result.total_time += edge->time;
            result.total_fare += edge->fare;

            char segment[200];
            sprintf(segment, "%s -> %s (%s, %.1f min, Rs.%.2f)", 
                    locations[from], locations[to], edge->transport_mode, 
                    edge->time, edge->fare);

            if (strlen(result.route_description) > 0) {
                strcat(result.route_description, "\n   ");
            }
            strcat(result.route_description, segment);
        }
    }

    return result;
}

int is_unique_route(const char* route_str) {
    for (int i = 0; i < unique_path_count; i++) {
        if (strcmp(unique_paths[i], route_str) == 0) {
            return 0;
        }
    }
    return 1;
}

void dfs_all_routes(int current, int dest, int visited[], int path[], int path_index, float total_time, float total_fare) {
    visited[current] = 1;
    path[path_index] = current;
    path_index++;

    if (current == dest) {
        char route_str[1000] = "";
        for (int i = 0; i < path_index; i++) {
            strcat(route_str, locations[path[i]]);
            if (i != path_index - 1) strcat(route_str, " -> ");
        }

        if (is_unique_route(route_str)) {
            strcpy(unique_paths[unique_path_count++], route_str);
            printf("\nRoute: %s", route_str);
            printf("\n   Total Time: %.1f minutes", total_time);
            printf("\n   Total Fare: Rs. %.2f\n", total_fare);
        }
    } else {
        Edge* edge = graph[current];
        while (edge != NULL) {
            int next = edge->to;
            if (!visited[next]) {
                dfs_all_routes(next, dest, visited, path, path_index, total_time + edge->time, total_fare + edge->fare);
            }
            edge = edge->next;
        }
    }

    visited[current] = 0;
}

void find_all_routes(int src, int dest) {
    printf("\n============================================================\n");
    printf("ALL POSSIBLE UNIQUE ROUTES FROM %s TO %s:\n", locations[src], locations[dest]);
    printf("============================================================\n");

    int visited[MAX_LOCATIONS] = {0};
    int path[MAX_LOCATIONS];
    unique_path_count = 0;
    dfs_all_routes(src, dest, visited, path, 0, 0, 0);
}

void display_locations() {
    printf("\nAvailable Locations:\n");
    for (int i = 0; i < location_count; i++) {
        printf("%d. %s\n", i + 1, locations[i]);
    }
}

void show_all_direct_routes(int from, int to) {
    printf("\nDIRECT ROUTES FROM %s TO %s:\n", locations[from], locations[to]);
    printf("--------------------------------------------------\n");

    Edge* edge = graph[from];
    int found = 0;
    while (edge != NULL) {
        if (edge->to == to) {
            printf("Route %d: %s -> %s (%s)\n", found + 1, 
                   locations[from], locations[to], edge->transport_mode);
            printf("   Time: %.1f minutes, Fare: Rs.%.2f\n", edge->time, edge->fare);
            found++;
        }
        edge = edge->next;
    }

    if (!found) {
        printf("No direct routes available.\n");
    } else {
        printf("Total direct routes: %d\n", found);
    }
}

void show_optimal_routes(int from, int to) {
    printf("\n============================================================\n");
    printf("OPTIMAL ROUTES (Using Dijkstra's Algorithm):\n");
    printf("============================================================\n");

    PathResult time_result = dijkstra(from, to, 1);
    PathResult fare_result = dijkstra(from, to, 0);

    if (time_result.total_time != INF) {
        printf("\nFASTEST ROUTE:\n");
        printf("   %s\n", time_result.route_description);
        printf("   Total Time: %.1f minutes\n", time_result.total_time);
        printf("   Total Fare: Rs.%.2f\n", time_result.total_fare);
        printf("   Stops: %d\n", time_result.path_length - 1);
    }

    if (fare_result.total_fare != INF) {
        printf("\nCHEAPEST ROUTE:\n");
        printf("   %s\n", fare_result.route_description);
        printf("   Total Time: %.1f minutes\n", fare_result.total_time);
        printf("   Total Fare: Rs.%.2f\n", fare_result.total_fare);
        printf("   Stops: %d\n", fare_result.path_length - 1);
    }

    if (time_result.total_time == INF && fare_result.total_fare == INF) {
        printf("\nNo route found between %s and %s\n", locations[from], locations[to]);
    }
}

int main() {
    printf("BANGALORE TRANSPORT ROUTE FINDER\n");
    printf("======================================\n");

    load_routes("routes.txt");

    while (1) {
        display_locations();

        int src, dest;
        printf("\nEnter source number (1-%d): ", location_count);
        if (scanf("%d", &src) != 1) {
            printf("Invalid input. Please enter a number.\n");
            while (getchar() != '\n');
            continue;
        }

        printf("Enter destination number (1-%d): ", location_count);
        if (scanf("%d", &dest) != 1) {
            printf("Invalid input. Please enter a number.\n");
            while (getchar() != '\n');
            continue;
        }

        src--; dest--;

        if (src == dest) {
            printf("Source and destination cannot be the same.\n");
            continue;
        }

        if (src < 0 || dest < 0 || src >= location_count || dest >= location_count) {
            printf("Invalid location selection. Please choose from 1 to %d.\n", location_count);
            continue;
        }

        show_all_direct_routes(src, dest);
        find_all_routes(src,dest);
        show_optimal_routes(src, dest);

        

        char cont;
        printf("\nDo you want to check another route? (y/n): ");
        scanf(" %c", &cont);
        if (cont != 'y' && cont != 'Y') break;

        printf("\n=======================================================================\n");
    }

    printf("\nThank you for using Bangalore Transport Route Finder.\n");
    return 0;
}
