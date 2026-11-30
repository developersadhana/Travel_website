#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h> // Required for tolower

#define MAX_LINE_LENGTH 1024
#define MAX_FIELD_LENGTH 512

// Helper Functions 

// Cross-platform case-insensitive string comparison (Works on Windows, Mac, and Linux without extra libraries)
int case_insensitive_match(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        if (tolower((unsigned char)*s1) != tolower((unsigned char)*s2)) {
            return 0; // Not a match
        }
        s1++;
        s2++;
    }
    return *s1 == *s2;
}

// Remove newlines (\n or \r) from the end of a string
void strip_newline(char *str) {
    int len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

// Format string to clean up the "+ADs-" mess from the CSV
// The CSV encodes semicolons as "+ADs-", so we replace that entire pattern with ", "
void format_string(char *str) {
    char result[MAX_FIELD_LENGTH];
    int j = 0;
    for (int i = 0; str[i]; i++) {
        // Detect "+ADs-" and replace with ", "
        if (str[i] == '+' && str[i+1] == 'A' && str[i+2] == 'D' && str[i+3] == 's' && str[i+4] == '-') {
            result[j++] = ',';
            result[j++] = ' ';
            i += 4; // skip over "ADs-" (loop will i++ past '-')
        } else {
            result[j++] = str[i];
        }
    }
    result[j] = '\0';
    strcpy(str, result);
}

// Main Program 

int main(int argc, char *argv[]) {
    // Check if Python sent the arguments
    if (argc < 3) {
        printf("Error: Missing arguments. Usage: ./travel_info <Source> <Destination>\n");
        return 1;
    }

    char *source_input = argv[1];
    char *target_dest = argv[2];

    FILE *file = fopen("travel_data.csv", "r");
    if (!file) {
        printf("Error: Could not open travel_data.csv. Is it in the same folder?\n");
        return 1;
    }

    char line[MAX_LINE_LENGTH];
    
    // Variables to hold CSV Data
    char dest_in_file[MAX_FIELD_LENGTH];
    char distance[MAX_FIELD_LENGTH];
    char time[MAX_FIELD_LENGTH];
    char transport[MAX_FIELD_LENGTH];
    char hotels[MAX_FIELD_LENGTH];
    
    int found = 0;

    // Read the CSV line by line
    // Skip header line
    fgets(line, sizeof(line), file); 

    while (fgets(line, sizeof(line), file)) {
        // Create a copy of the line because strtok modifies it
        char line_copy[MAX_LINE_LENGTH];
        strcpy(line_copy, line);

        // Parse Destination
        char *token = strtok(line_copy, ",");
        if (token) strcpy(dest_in_file, token);
        else continue;

        // Check for Match (Case Insensitive)
        if (case_insensitive_match(dest_in_file, target_dest)) {
            
            // We found the row! Now get the rest of the data.
            token = strtok(NULL, ",");
            if (token) strcpy(distance, token);

            token = strtok(NULL, ",");
            if (token) strcpy(time, token);

            token = strtok(NULL, ",");
            if (token) strcpy(transport, token);

            // The last token (Hotels) goes until the end of the line
            // We use "\n" as delimiter to catch everything else
            token = strtok(NULL, "\n"); 
            if (token) strcpy(hotels, token);

            //  Clean Data
            strip_newline(hotels); // Remove invisible line breaks
            format_string(transport);
            format_string(hotels);

            // Output formatted result for Python to capture
            // We include the Source Input here so it confirms the full trip
            printf("<h3>Trip Details: %s ➝ %s</h3>", source_input, dest_in_file);
            printf("<ul>");
            printf("<li><strong>Distance:</strong> %s km</li>", distance);
            printf("<li><strong>Est. Time:</strong> %s hours</li>", time);
            printf("<li><strong>Transport:</strong> %s</li>", transport);
            printf("<li><strong>Hotels:</strong> %s</li>", hotels);
            printf("</ul>");
            
            found = 1;
            break;
        }
    }

    fclose(file);

    if (!found) {
        printf("<h3>We couldn't find details for '%s'.</h3> <p>Please try checking the spelling or choose a destination from the list.</p>", target_dest);
    }

    return 0;
}
