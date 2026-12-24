#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <curl/curl.h>
#include <string.h>
#include <cjson/cJSON.h>
#include <stdlib.h>

void hypr_notify(int icon, int time_s, const char *color, const char *message) {
    char cmd[512];
    int time_ms = time_s * 1000;
    snprintf(cmd, sizeof(cmd), "hyprctl notify %d %d '%s' '%s'", icon, time_ms, color, message);
    system(cmd);
}

struct buff {
    char *data;
    size_t size;
};

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t chunk = size * nmemb;
    struct buff *buf = (struct buff *)userp;

    char *ptr = realloc(buf->data, buf->size + chunk + 1);
    if (!ptr) {
        return 0;
    }

    buf->data = ptr;
    memcpy(&(buf->data[buf->size]), contents, chunk);
    buf->size += chunk;
    buf->data[buf->size] = '\0';
    return chunk;
}

void printit(const char *responsetr) {
    cJSON *root = cJSON_Parse(responsetr);
    if(!root) {
        return;
    }

    cJSON *message = cJSON_GetObjectItemCaseSensitive(root, "message");
    cJSON *content = cJSON_GetObjectItemCaseSensitive(message, "content");

    if(cJSON_IsString(content) && (content->valuestring != NULL)) {
        printf("%s\n", content->valuestring);
        hypr_notify(1, 5, "0", content->valuestring);
    } else {
        return;
    }

    cJSON_Delete(root);
}

int main(void) {
    CURL *curl;
    CURLcode res;

    struct buff response = { .data = malloc(1), .size = 0 };
    struct curl_slist *headers = NULL;

    headers = curl_slist_append(headers, "Content-Type: application/json");

    system("{ journalctl -b -p warning..emerg --no-pager; echo '=== TODAY PACMAN ==='; grep \"$(date +%Y-%m-%d)\" /var/log/pacman.log || true; } > main.txt");

    FILE *f = fopen("main.txt", "rb");

    if(!f) {
        perror("fopen");
        return 1;
    }
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *file_data = malloc(fsize +1);
    fread(file_data, 1, fsize, f);
    file_data[fsize] = '\0';
    fclose(f);

    for (long i = 0; i < fsize; i++) {
    if (file_data[i] == '"' || file_data[i] == '\n' || file_data[i] == '\r' || file_data[i] == '\t' || file_data[i] == '\\') {
        file_data[i] = ' ';
        }
    }

    const char *json_data =
        "{"
        "  \"model\": \"qwen3.5:9b\","
        "  \"think\": false,"
        "  \"stream\": false,"
        "  \"options\": { \"num_ctx\": 16384 },"
        "  \"messages\": ["
        "    {"
        "      \"role\": \"user\","
        "      \"content\": \"tell me like this: 'Warnings: (number of threats)' if theres a virus or something suspicous that could harm me, nothing extra just what i told you, dont print anything extra just that for now %s\""
        "    }"
        "  ]"
        "}";

    size_t json_len = strlen(json_data) +fsize + 1;
    char *json_data2 = malloc(json_len);
    snprintf(json_data2, json_len, json_data, file_data);

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if(curl) {
        curl_easy_setopt(curl, CURLOPT_URL, "http://localhost:11434/api/chat");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_data2);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);


        res = curl_easy_perform(curl);

        if(res != CURLE_OK) {
            hypr_notify(1, 5, "0", "error");
        } else {
            printit(response.data);
        }

        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
    }
    free(response.data);
    curl_global_cleanup();

return 0;
}
jane mangos/loganal on  master [?] via C v16.2.1-gcc ❯
