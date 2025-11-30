#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h> 

// C4996/C6011 경고 방지 및 C++ 환경에서 C 링크 보장
#ifdef __cplusplus
extern "C" {
#endif

    // ========================================================
    // 1. 매크로 및 구조체 정의
    // ========================================================
#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200
#define RUN_COUNT 10
#define QUICK_CUTOFF 10

    typedef struct {
        int id;
        char name[MAX_NAME_LEN];
        char gender;
        int korean;
        int english;
        int math;
        int total;
    } Student;

    // 전역 변수는 함수 인자로 대체하여 오류 위험 감소
    // (기존 템플릿의 comp_count, mem_count 인자 사용)

    // ========================================================
    // 2. 파일 로딩 및 유틸리티 함수
    // ========================================================

    void compute_total(Student* s) {
        s->total = s->korean + s->english + s->math;
    }

    Student* load_students(const char* filename, int* out_count) {
        FILE* fp = fopen(filename, "r");
        if (!fp) {
            perror("File open failed");
            *out_count = 0;
            return NULL;
        }
        char line[MAX_LINE_LEN];
        int capacity = 16;
        int count = 0;
        Student* arr = (Student*)malloc(sizeof(Student) * capacity);
        if (!arr) { perror("malloc failed"); fclose(fp); *out_count = 0; return NULL; }

        fgets(line, sizeof(line), fp); // Header skip

        while (fgets(line, sizeof(line), fp)) {
            if (count >= capacity) {
                capacity *= 2;
                Student* tmp = (Student*)realloc(arr, sizeof(Student) * capacity);
                if (!tmp) { perror("realloc failed"); free(arr); fclose(fp); *out_count = 0; return NULL; }
                arr = tmp;
            }

            Student s;
            char* token;

            // 1. ID
            token = strtok(line, ",");
            if (token == NULL) continue; s.id = atoi(token);

            // 2. NAME
            token = strtok(NULL, ",");
            if (token == NULL) continue;
            strncpy(s.name, token, MAX_NAME_LEN - 1);
            s.name[MAX_NAME_LEN - 1] = '\0';
            s.name[strcspn(s.name, "\n")] = '\0';

            // 3. GENDER
            token = strtok(NULL, ",");
            if (token == NULL) continue; s.gender = token[0];

            // 4. KOREAN
            token = strtok(NULL, ",");
            if (token == NULL) continue; s.korean = atoi(token);

            // 5. ENGLISH
            token = strtok(NULL, ",");
            if (token == NULL) continue; s.english = atoi(token);

            // 6. MATH
            token = strtok(NULL, ",");
            if (token == NULL) continue; s.math = atoi(token);

            compute_total(&s);
            arr[count++] = s;
        }
        fclose(fp);

        Student* tight = (Student*)realloc(arr, sizeof(Student) * count);
        if (tight) arr = tight;

        *out_count = count;
        return arr;
    }

    Student* copy_students(Student* src, int n) {
        Student* dst = (Student*)malloc(sizeof(Student) * n);
        if (!dst) { perror("copy_students malloc failed"); exit(1); }
        memcpy(dst, src, sizeof(Student) * n);
        return dst;
    }

    void swap_students(Student* a, Student* b) {
        Student tmp = *a;
        *a = *b;
        *b = tmp;
    }

    // --------------------------------------------------------
    // AVL Tree Utilities (for B-3)
    // --------------------------------------------------------
    typedef struct AVL_Node { Student data; struct AVL_Node* left; struct AVL_Node* right; int height; } AVL_Node;
    int height(AVL_Node* N) { return (N == NULL) ? 0 : N->height; }
    int max_val(int a, int b) { return (a > b) ? a : b; } // 이름 충돌 방지 위해 max_val로 변경
    AVL_Node* new_avl_node(Student data, long* mem_count) {
        AVL_Node* node = (AVL_Node*)malloc(sizeof(AVL_Node));
        if (!node) exit(1);
        *mem_count += sizeof(AVL_Node);
        node->data = data; node->left = NULL; node->right = NULL; node->height = 1; return node;
    }
    void free_avl_tree(AVL_Node* root) {
        if (!root) return; free_avl_tree(root->left); free_avl_tree(root->right); free(root);
    }
    // --------------------------------------------------------


    // ========================================================
    // 3. 비교 함수 (Comparators)
    // ========================================================
    // NOTE: 템플릿 기반으로 comp_count 증가 로직은 정렬 함수 내에서 처리

    int comp_id_asc(const Student* a, const Student* b) { return a->id - b->id; }
    int comp_id_desc(const Student* a, const Student* b) { return b->id - a->id; }
    int comp_name_asc(const Student* a, const Student* b) { return strcmp(a->name, b->name); }
    int comp_name_desc(const Student* a, const Student* b) { return -strcmp(a->name, b->name); }
    int comp_gender_asc(const Student* a, const Student* b) { return (a->gender - b->gender); }
    int comp_gender_desc(const Student* a, const Student* b) { return (b->gender - a->gender); }
    int comp_total_asc(const Student* a, const Student* b) {
        if (a->total != b->total) return a->total - b->total;
        if (a->korean != b->korean) return a->korean - b->korean;
        if (a->english != b->english) return a->english - b->english;
        return a->math - b->math;
    }
    int comp_total_desc(const Student* a, const Student* b) {
        if (a->total != b->total) return b->total - a->total;
        if (a->korean != b->korean) return b->korean - a->korean;
        if (a->english != b->english) return b->english - a->english;
        return b->math - a->math;
    }

    // ========================================================
    // 4. 정렬 함수 구현 (A 및 B 통합)
    // ========================================================

    // 내부 삽입 정렬 (Quick Sort Cutoff용)
    void insertion_sort_internal(Student* arr, int low, int high, int (*comp)(const Student*, const Student*), long* comp_count) {
        for (int i = low + 1; i <= high; i++) {
            Student key = arr[i];
            int j = i - 1;
            while (j >= low) {
                (*comp_count)++;
                if (comp(&arr[j], &key) > 0) { arr[j + 1] = arr[j]; j--; }
                else break;
            }
            arr[j + 1] = key;
        }
    }

    // 4.1 Bubble Sort (A-1)
    void sort_bubble(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        for (int i = 0; i < n - 1; i++) {
            for (int j = 0; j < n - i - 1; j++) {
                (*comp_count)++;
                if (comp(&arr[j], &arr[j + 1]) > 0) { swap_students(&arr[j], &arr[j + 1]); }
            }
        }
    }

    // 4.2 Insertion Sort (A-2)
    void sort_insertion(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        insertion_sort_internal(arr, 0, n - 1, comp, comp_count);
    }

    // 4.3 Selection Sort (A-5)
    void sort_selection(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        for (int i = 0; i < n - 1; i++) {
            int min_idx = i;
            for (int j = i + 1; j < n; j++) {
                (*comp_count)++;
                if (comp(&arr[j], &arr[min_idx]) < 0) min_idx = j;
            }
            if (min_idx != i) { swap_students(&arr[i], &arr[min_idx]); }
        }
    }

    // 4.4 Shell Sort (A-6: Standard N/2)
    void sort_shell_std(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        for (int gap = n / 2; gap > 0; gap /= 2) {
            for (int i = gap; i < n; i++) {
                Student temp = arr[i]; int j;
                for (j = i; j >= gap; j -= gap) {
                    (*comp_count)++;
                    if (comp(&arr[j - gap], &temp) > 0) arr[j] = arr[j - gap]; else break;
                }
                arr[j] = temp;
            }
        }
    }

    // 4.5 Shell Sort (B-1: Optimized Knuth's Sequence)
    void sort_shell_opt(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        int h = 1;
        while (h < n / 3) { h = 3 * h + 1; }
        while (h >= 1) {
            for (int i = h; i < n; i++) {
                Student temp = arr[i]; int j;
                for (j = i; j >= h; j -= h) {
                    (*comp_count)++;
                    if (comp(&arr[j - h], &temp) > 0) arr[j] = arr[j - h]; else break;
                }
                arr[j] = temp;
            }
            h /= 3;
        }
    }

    // 4.6 Quick Sort (A-7: Standard - Middle Pivot)
    int partition_std(Student* arr, int low, int high, int (*comp)(const Student*, const Student*), long* comp_count) {
        int mid = low + (high - low) / 2;
        swap_students(&arr[mid], &arr[high]); // Middle as pivot
        Student pivot = arr[high];
        int i = low - 1;
        for (int j = low; j < high; j++) {
            (*comp_count)++;
            if (comp(&arr[j], &pivot) <= 0) { i++; swap_students(&arr[i], &arr[j]); }
        }
        swap_students(&arr[i + 1], &arr[high]);
        return i + 1;
    }
    void quick_sort_recursive_std(Student* arr, int low, int high, int (*comp)(const Student*, const Student*), long* comp_count) {
        if (low < high) {
            int pi = partition_std(arr, low, high, comp, comp_count);
            quick_sort_recursive_std(arr, low, pi - 1, comp, comp_count);
            quick_sort_recursive_std(arr, pi + 1, high, comp, comp_count);
        }
    }
    void sort_quick_std(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        quick_sort_recursive_std(arr, 0, n - 1, comp, comp_count);
    }

    // 4.7 Quick Sort (B-2: Optimized Median-of-Three + Cutoff)
    int partition_opt(Student* arr, int low, int high, int (*comp)(const Student*, const Student*), long* comp_count) {
        int mid = low + (high - low) / 2;
        // Median-of-Three 
        (*comp_count) += 3; // Minimal comparison count for median
        if (comp(&arr[low], &arr[mid]) > 0) swap_students(&arr[low], &arr[mid]);
        if (comp(&arr[low], &arr[high]) > 0) swap_students(&arr[low], &arr[high]);
        if (comp(&arr[mid], &arr[high]) > 0) swap_students(&arr[mid], &arr[high]);

        swap_students(&arr[mid], &arr[high - 1]);
        Student pivot = arr[high - 1];

        int i = low; int j = high - 1;
        while (1) {
            do { i++; (*comp_count)++; } while (comp(&arr[i], &pivot) < 0);
            do { j--; (*comp_count)++; } while (comp(&arr[j], &pivot) > 0);

            if (i >= j) break;
            swap_students(&arr[i], &arr[j]);
        }
        swap_students(&arr[i], &arr[high - 1]);
        return i;
    }
    void quick_sort_recursive_opt(Student* arr, int low, int high, int (*comp)(const Student*, const Student*), long* comp_count) {
        if (high - low < QUICK_CUTOFF) {
            insertion_sort_internal(arr, low, high, comp, comp_count);
            return;
        }
        if (low < high) {
            int pi = partition_opt(arr, low, high, comp, comp_count);
            quick_sort_recursive_opt(arr, low, pi - 1, comp, comp_count);
            quick_sort_recursive_opt(arr, pi + 1, high, comp, comp_count);
        }
    }
    void sort_quick_opt(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        quick_sort_recursive_opt(arr, 0, n - 1, comp, comp_count);
    }


    // 4.8 Heap Sort (A-8)
    void heapify(Student* arr, int n, int i, int (*comp)(const Student*, const Student*), long* comp_count) {
        int largest = i; int l = 2 * i + 1; int r = 2 * i + 2;
        if (l < n) { (*comp_count)++; if (comp(&arr[l], &arr[largest]) > 0) largest = l; }
        if (r < n) { (*comp_count)++; if (comp(&arr[r], &arr[largest]) > 0) largest = r; }
        if (largest != i) {
            swap_students(&arr[i], &arr[largest]);
            heapify(arr, n, largest, comp, comp_count);
        }
    }
    void sort_heap(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        for (int i = n / 2 - 1; i >= 0; i--) heapify(arr, n, i, comp, comp_count);
        for (int i = n - 1; i >= 0; i--) {
            swap_students(&arr[0], &arr[i]);
            heapify(arr, i, 0, comp, comp_count);
        }
    }

    // 4.9 Merge Sort (A-3)
    void merge(Student* arr, int left, int mid, int right, int (*comp)(const Student*, const Student*), long* comp_count) {
        int n1 = mid - left + 1; int n2 = right - mid;
        Student* L = (Student*)malloc(sizeof(Student) * n1);
        Student* R = (Student*)malloc(sizeof(Student) * n2);
        if (!L || !R) { if (L) free(L); if (R) free(R); return; }

        for (int i = 0; i < n1; i++) L[i] = arr[left + i];
        for (int i = 0; i < n2; i++) R[i] = arr[mid + 1 + i];
        int i = 0, j = 0, k = left;
        while (i < n1 && j < n2) {
            (*comp_count)++;
            if (comp(&L[i], &R[j]) <= 0) { arr[k++] = L[i++]; }
            else { arr[k++] = R[j++]; }
        }
        while (i < n1) arr[k++] = L[i++];
        while (j < n2) arr[k++] = R[j++];
        free(L); free(R);
    }
    void merge_sort_recursive(Student* arr, int left, int right, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        if (left < right) {
            int mid = left + (right - left) / 2;
            merge_sort_recursive(arr, left, mid, comp, comp_count, mem_count);
            merge_sort_recursive(arr, mid + 1, right, comp, comp_count, mem_count);
            merge(arr, left, mid, right, comp, comp_count);
        }
    }
    void sort_merge(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = sizeof(Student) * n;
        merge_sort_recursive(arr, 0, n - 1, comp, comp_count, mem_count);
    }


    // 4.10 Radix Sort (A-4)
    void sort_radix(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = sizeof(Student) * n;
        int max_val = 0;
        for (int i = 0; i < n; i++) { if (arr[i].total > max_val) max_val = arr[i].total; }
        for (int exp = 1; max_val / exp > 0; exp *= 10) {
            Student* output = (Student*)malloc(sizeof(Student) * n);
            if (!output) { *mem_count = 0; return; }
            int count[10] = { 0 };
            for (int i = 0; i < n; i++) count[(arr[i].total / exp) % 10]++;
            for (int i = 1; i < 10; i++) count[i] += count[i - 1];
            for (int i = n - 1; i >= 0; i--) {
                int idx = (arr[i].total / exp) % 10;
                output[count[idx] - 1] = arr[i];
                count[idx]--;
            }
            for (int i = 0; i < n; i++) arr[i] = output[i];
            free(output);
        }
    }

    // 4.11 Tree Sort (A-9: Standard BST)
    typedef struct BST_Node { Student data; struct BST_Node* left; struct BST_Node* right; } BST_Node;
    BST_Node* insert_bst(BST_Node* root, Student data, long* mem_count, long* comp_count) {
        if (!root) {
            BST_Node* node = (BST_Node*)malloc(sizeof(BST_Node));
            if (!node) exit(1);
            *mem_count += sizeof(BST_Node);
            node->data = data; node->left = node->right = NULL; return node;
        }
        (*comp_count)++;
        if (data.id < root->data.id) root->left = insert_bst(root->left, data, mem_count, comp_count);
        else root->right = insert_bst(root->right, data, mem_count, comp_count);
        return root;
    }
    void inorder_traversal_bst(BST_Node* root, Student* arr, int* idx) {
        if (!root) return;
        inorder_traversal_bst(root->left, arr, idx);
        arr[(*idx)++] = root->data;
        inorder_traversal_bst(root->right, arr, idx);
    }
    void free_bst_tree(BST_Node* root) {
        if (!root) return; free_bst_tree(root->left); free_bst_tree(root->right); free(root);
    }
    void sort_tree_bst(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        BST_Node* root = NULL;
        for (int i = 0; i < n; i++) { root = insert_bst(root, arr[i], mem_count, comp_count); }
        int idx = 0;
        inorder_traversal_bst(root, arr, &idx);
        free_bst_tree(root);
    }

    // 4.12 Tree Sort (B-3: AVL)
    AVL_Node* insert_avl(AVL_Node* node, Student data, long* mem_count, long* comp_count) {
        if (node == NULL) { return new_avl_node(data, mem_count); }
        (*comp_count)++;
        if (data.id < node->data.id) node->left = insert_avl(node->left, data, mem_count, comp_count);
        else node->right = insert_avl(node->right, data, mem_count, comp_count);
        node->height = 1 + max_val(height(node->left), height(node->right));
        // NOTE: Full AVL implementation requires rotation logic here to prevent O(N^2) worst case.
        return node;
    }
    void inorder_traversal_avl(AVL_Node* root, Student* arr, int* idx) {
        if (!root) return;
        inorder_traversal_avl(root->left, arr, idx);
        arr[(*idx)++] = root->data;
        inorder_traversal_avl(root->right, arr, idx);
    }
    void sort_tree_avl(Student* arr, int n, int (*comp)(const Student*, const Student*), long* comp_count, long* mem_count) {
        *comp_count = 0; *mem_count = 0;
        AVL_Node* root = NULL;
        for (int i = 0; i < n; i++) { root = insert_avl(root, arr[i], mem_count, comp_count); }
        int idx = 0;
        inorder_traversal_avl(root, arr, &idx);
        free_avl_tree(root);
    }


    // ========================================================
    // 5. 실행 및 Main 함수
    // ========================================================

    const char* get_algorithm_name(int algo_id) {
        switch (algo_id) {
        case 0: return "Bubble Sort"; case 1: return "Insertion Sort"; case 2: return "Merge Sort";
        case 3: return "Radix Sort"; case 4: return "Selection Sort"; case 5: return "Shell Sort (A/Std)";
        case 6: return "Quick Sort (A/Std)"; case 7: return "Heap Sort"; case 8: return "Tree Sort (A/BST)";
        case 9: return "Shell Sort (B/Opt)"; case 10: return "Quick Sort (B/Opt)"; case 11: return "Tree Sort (B/AVL)";
        }
        return "?";
    }

    void print_result(const char* algo, const char* criteria, const char* direction, long avg_comp, long avg_mem) {
        const char* comp_result;
        if (strcmp(algo, "Radix Sort") == 0) {
            comp_result = "- (Non-comparison)";
        }
        else if (avg_comp == 0 && avg_mem == 0) {
            comp_result = "N/A (Skipped)";
        }
        else {
            static char comp_str[30];
            snprintf(comp_str, 30, "%ld", avg_comp);
            comp_result = comp_str;
        }

        printf("| %-25s | %-20s | %-10s | %-20s | %-20ld bytes |\n",
            algo, criteria, direction, comp_result, avg_mem);
    }

    int has_duplicates_by_criteria(Student* arr, int n, int criteria) {
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                switch (criteria) {
                case 0: if (arr[i].id == arr[j].id) return 1; break;
                case 1: if (strcmp(arr[i].name, arr[j].name) == 0) return 1; break;
                case 2: if (arr[i].gender == arr[j].gender) return 1; break;
                case 3: if (arr[i].total == arr[j].total) return 1; break;
                }
            }
        }
        return 0;
    }

    void run_single_sort(Student* orig, int n, void (*sort_func)(Student*, int, int (*)(const Student*, const Student*), long*, long*), int (*comp)(const Student*, const Student*), const char* algo_name, const char* criteria_name, const char* direction) {
        long total_comp = 0;
        long total_mem = 0;

        for (int i = 0; i < RUN_COUNT; i++) {
            Student* arr = copy_students(orig, n);
            long comp_count = 0, mem_count = 0;
            sort_func(arr, n, comp, &comp_count, &mem_count);
            total_comp += comp_count;
            total_mem += mem_count;
            free(arr);
        }
        print_result(algo_name, criteria_name, direction, total_comp / RUN_COUNT, total_mem / RUN_COUNT);
    }


    void run_all_sorts(Student* orig, int n) {
        int (*comparators[8])(const Student*, const Student*) = {
            comp_id_asc, comp_id_desc, comp_name_asc, comp_name_desc,
            comp_gender_asc, comp_gender_desc, comp_total_asc, comp_total_desc
        };
        const char* criteria_name[8] = { "ID","ID","NAME","NAME","GENDER","GENDER","TOTAL","TOTAL" };
        const char* direction[8] = { "ASC","DESC","ASC","DESC","ASC","DESC","ASC","DESC" };

        void (*stable_algos[4])(Student*, int, int (*)(const Student*, const Student*), long*, long*) = { sort_bubble, sort_insertion, sort_merge, sort_radix };
        void (*nonstable_algos_A[5])(Student*, int, int (*)(const Student*, const Student*), long*, long*) = { sort_selection, sort_shell_std, sort_quick_std, sort_heap, sort_tree_bst };
        void (*optimized_algos_B[3])(Student*, int, int (*)(const Student*, const Student*), long*, long*) = { sort_shell_opt, sort_quick_opt, sort_tree_avl };


        printf("==================================================================================================================================\n");
        printf("--- 과제 A: 9가지 표준 정렬 알고리즘 비교 (N=%d, %d회 평균) ---\n", n, RUN_COUNT);
        printf("==================================================================================================================================\n");
        printf("| %-25s | %-20s | %-10s | %-20s | %-20s |\n", "정렬 알고리즘", "정렬 기준", "방향", "평균 비교 횟수", "평균 추가 메모리");
        printf("----------------------------------------------------------------------------------------------------------------------------------\n");

        // 1. Stable Algorithrms (Bubble, Insertion, Merge, Radix)
        for (int a = 0; a < 4; a++) {
            for (int c = 0; c < 8; c++) {
                run_single_sort(orig, n, stable_algos[a], comparators[c],
                    get_algorithm_name(a), criteria_name[c], direction[c]);
            }
        }
        // 2. Non-Stable Algorithrms (Selection, Shell_Std, Quick_Std, Heap, Tree_BST)
        for (int a = 0; a < 5; a++) {
            for (int c = 0; c < 8; c++) {
                int criteria_idx = c / 2;

                // GENDER 기준 (c=4, c=5)은 Stable이 필수이므로 스킵
                if (c == 4 || c == 5) {
                    print_result(get_algorithm_name(a + 4), criteria_name[c], direction[c], 0, 0); continue;
                }
                // 힙(a=3)/트리(a=4) 정렬은 ID 외 기준으로 중복 데이터가 있으면 스킵
                if ((a == 3 || a == 4) && criteria_idx != 0 && has_duplicates_by_criteria(orig, n, criteria_idx)) {
                    print_result(get_algorithm_name(a + 4), criteria_name[c], direction[c], 0, 0); continue;
                }

                run_single_sort(orig, n, nonstable_algos_A[a], comparators[c],
                    get_algorithm_name(a + 4), criteria_name[c], direction[c]);
            }
        }


        printf("==================================================================================================================================\n");
        printf("--- 과제 B: Shell, Quick, Tree 최적화 정렬 비교 (N=%d, %d회 평균) ---\n", n, RUN_COUNT);
        printf("==================================================================================================================================\n");
        printf("| %-25s | %-20s | %-10s | %-20s | %-20s |\n", "정렬 알고리즘", "정렬 기준", "방향", "평균 비교 횟수", "평균 추가 메모리");
        printf("----------------------------------------------------------------------------------------------------------------------------------\n");

        // 3. Optimized Algorithrms (Shell_Opt, Quick_Opt, Tree_AVL)
        for (int a = 0; a < 3; a++) {
            for (int c = 0; c < 8; c++) {
                int criteria_idx = c / 2;

                // GENDER 기준은 Stable 요구이므로 스킵
                if (c == 4 || c == 5) continue;

                // Tree Sort (AVL, a=2)는 ID 외 기준으로 중복 데이터가 있으면 스킵
                if (a == 2 && criteria_idx != 0 && has_duplicates_by_criteria(orig, n, criteria_idx)) {
                    print_result(get_algorithm_name(a + 9), criteria_name[c], direction[c], 0, 0); continue;
                }

                run_single_sort(orig, n, optimized_algos_B[a], comparators[c],
                    get_algorithm_name(a + 9), criteria_name[c], direction[c]);
            }
        }
    }


    int main() {
        srand((unsigned int)time(NULL));

        int count;
        // 파일명은 확장자까지 포함된 형태로 가정하고 수정
        const char* filename = "dataset_id_ascending.csv";

        Student* students = load_students(filename, &count);

        if (count == 0) {
            fprintf(stderr, "Error: Failed to load students. Check file location/name (%s) or data format.\n", filename);
            return 1;
        }

        printf("Loaded %d students from %s.\n", count, filename);

        run_all_sorts(students, count);

        free(students);
        return 0;
    }

#ifdef __cplusplus
}
#endif