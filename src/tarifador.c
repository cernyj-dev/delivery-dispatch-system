// Stand-in for the pricing program supplied with the course assignment.
// Reads "<origin> <destination> <weight>" lines from stdin and answers each one
// with "<distance_km> <price_eur>". Ends on EOF.
#include <stdio.h>
#include <string.h>

int main(void) {
    char line[256];
    char origin[32];
    char destination[32];
    double weight;

    while(fgets(line, sizeof(line), stdin) != NULL) {
        if(sscanf(line, "%31s %31s %lf", origin, destination, &weight) == 3) {
            // made up, but deterministic: the same request always costs the same
            double distance = (strlen(origin) + strlen(destination)) * 0.3;
            double price = 1.5 + distance * 0.6 + weight * 0.5;
            printf("%.1f %.2f\n", distance, price);
        }
        else {
            printf("0.0 0.00\n");
        }
        fflush(stdout); // stdout is a pipe -> fully buffered, the central would wait forever
    }
    return 0;
}
