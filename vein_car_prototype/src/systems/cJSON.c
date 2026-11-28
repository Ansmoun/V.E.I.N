#include <string.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <limits.h>
#include <ctype.h>
#include <float.h>
#include "cJSON.h"

#ifdef true
#undef true
#endif
#define true ((cJSON_bool)1)

#ifdef false
#undef false
#endif
#define false ((cJSON_bool)0)

#ifndef isinf
#define isinf(d) (isnan((d - d)) && !isnan(d))
#endif
#ifndef isnan
#define isnan(d) (d != d)
#endif

#ifndef NAN
#ifdef _WIN32
#define NAN sqrt(-1.0)
#else
#define NAN 0.0/0.0
#endif
#endif

typedef struct {
    const unsigned char *json;
    size_t position;
} error;
static error global_error = { NULL, 0 };

typedef struct internal_hooks {
    void *(CJSON_CDECL *allocate)(size_t size);
    void (CJSON_CDECL *deallocate)(void *pointer);
    void *(CJSON_CDECL *reallocate)(void *pointer, size_t size);
} internal_hooks;

#if defined(_MSC_VER)
static void * CJSON_CDECL internal_malloc(size_t size) { return malloc(size); }
static void CJSON_CDECL internal_free(void *pointer) { free(pointer); }
static void * CJSON_CDECL internal_realloc(void *pointer, size_t size) { return realloc(pointer, size); }
#else
#define internal_malloc malloc
#define internal_free free
#define internal_realloc realloc
#endif

static internal_hooks global_hooks = { internal_malloc, internal_free, internal_realloc };

CJSON_PUBLIC(void) cJSON_InitHooks(cJSON_Hooks* hooks) {
    if (hooks == NULL) {
        global_hooks.allocate = malloc;
        global_hooks.deallocate = free;
        global_hooks.reallocate = realloc;
        return;
    }
    global_hooks.allocate = (hooks->malloc_fn != NULL) ? hooks->malloc_fn : malloc;
    global_hooks.deallocate = (hooks->free_fn != NULL) ? hooks->free_fn : free;
    global_hooks.reallocate = NULL;
    if ((global_hooks.allocate == malloc) && (global_hooks.deallocate == free)) {
        global_hooks.reallocate = realloc;
    }
}

static cJSON *cJSON_New_Item(const internal_hooks * const hooks) {
    cJSON* node = (cJSON*)hooks->allocate(sizeof(cJSON));
    if (node) memset(node, '\0', sizeof(cJSON));
    return node;
}

CJSON_PUBLIC(void) cJSON_Delete(cJSON *item) {
    cJSON *next = NULL;
    while (item != NULL) {
        next = item->next;
        if (!(item->type & cJSON_IsReference) && (item->child != NULL)) {
            cJSON_Delete(item->child);
        }
        if (!(item->type & cJSON_IsReference) && (item->valuestring != NULL)) {
            global_hooks.deallocate(item->valuestring);
        }
        if (!(item->type & cJSON_StringIsConst) && (item->string != NULL)) {
            global_hooks.deallocate(item->string);
        }
        global_hooks.deallocate(item);
        item = next;
    }
}

static unsigned char* cJSON_strdup(const unsigned char* string, const internal_hooks * const hooks) {
    size_t length = 0;
    unsigned char *copy = NULL;
    if (string == NULL) return NULL;
    length = strlen((const char*)string) + sizeof("");
    copy = (unsigned char*)hooks->allocate(length);
    if (copy == NULL) return NULL;
    memcpy(copy, string, length);
    return copy;
}

CJSON_PUBLIC(char *) cJSON_GetStringValue(const cJSON * const item) {
    if (!cJSON_IsString(item)) return NULL;
    return item->valuestring;
}

CJSON_PUBLIC(double) cJSON_GetNumberValue(const cJSON * const item) {
    if (!cJSON_IsNumber(item)) return (double)NAN;
    return item->valuedouble;
}

typedef struct {
    const unsigned char *content;
    size_t length;
    size_t offset;
    size_t depth;
    internal_hooks hooks;
} parse_buffer;

#define can_read(buffer, size) ((buffer != NULL) && (((buffer)->offset + size) <= (buffer)->length))
#define can_access_at_index(buffer, index) ((buffer != NULL) && (((buffer)->offset + index) < (buffer)->length))
#define cannot_access_at_index(buffer, index) (!can_access_at_index(buffer, index))
#define buffer_at_offset(buffer) ((buffer)->content + (buffer)->offset)

static cJSON_bool parse_number(cJSON * const item, parse_buffer * const input_buffer) {
    double number = 0;
    unsigned char *after_end = NULL;
    unsigned char *number_c_string;
    size_t i = 0;
    size_t number_string_length = 0;
    cJSON_bool has_decimal_point = false;

    if ((input_buffer == NULL) || (input_buffer->content == NULL)) return false;

    for (i = 0; can_access_at_index(input_buffer, i); i++) {
        switch (buffer_at_offset(input_buffer)[i]) {
            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7': case '8': case '9':
            case '+': case '-': case 'e': case 'E':
                number_string_length++;
                break;
            case '.':
                number_string_length++;
                has_decimal_point = true;
                break;
            default:
                goto loop_end;
        }
    }
loop_end:
    number_c_string = (unsigned char *) input_buffer->hooks.allocate(number_string_length + 1);
    if (number_c_string == NULL) return false;
    memcpy(number_c_string, buffer_at_offset(input_buffer), number_string_length);
    number_c_string[number_string_length] = '\0';

    number = strtod((const char*)number_c_string, (char**)&after_end);
    if (number_c_string == after_end) {
        input_buffer->hooks.deallocate(number_c_string);
        return false;
    }

    item->valuedouble = number;
    if (number >= INT_MAX) item->valueint = INT_MAX;
    else if (number <= (double)INT_MIN) item->valueint = INT_MIN;
    else item->valueint = (int)number;

    item->type = cJSON_Number;
    input_buffer->offset += (size_t)(after_end - number_c_string);
    input_buffer->hooks.deallocate(number_c_string);
    return true;
}

static unsigned parse_hex4(const unsigned char * const input) {
    unsigned int h = 0;
    size_t i = 0;
    for (i = 0; i < 4; i++) {
        if ((input[i] >= '0') && (input[i] <= '9')) h += (unsigned int) input[i] - '0';
        else if ((input[i] >= 'A') && (input[i] <= 'F')) h += (unsigned int) 10 + input[i] - 'A';
        else if ((input[i] >= 'a') && (input[i] <= 'f')) h += (unsigned int) 10 + input[i] - 'a';
        else return 0;
        if (i < 3) h = h << 4;
    }
    return h;
}

static unsigned char utf16_literal_to_utf8(const unsigned char * const input_pointer, const unsigned char * const input_end, unsigned char **output_pointer) {
    long unsigned int codepoint = 0;
    unsigned int first_code = 0;
    const unsigned char *first_sequence = input_pointer;
    unsigned char utf8_length = 0;
    unsigned char utf8_position = 0;
    unsigned char sequence_length = 0;
    unsigned char first_byte_mark = 0;

    if ((input_end - first_sequence) < 6) goto fail;
    first_code = parse_hex4(first_sequence + 2);
    if (((first_code >= 0xDC00) && (first_code <= 0xDFFF))) goto fail;

    if ((first_code >= 0xD800) && (first_code <= 0xDBFF)) {
        const unsigned char *second_sequence = first_sequence + 6;
        unsigned int second_code = 0;
        sequence_length = 12;
        if ((input_end - second_sequence) < 6) goto fail;
        if ((second_sequence[0] != '\\') || (second_sequence[1] != 'u')) goto fail;
        second_code = parse_hex4(second_sequence + 2);
        if ((second_code < 0xDC00) || (second_code > 0xDFFF)) goto fail;
        codepoint = 0x10000 + (((first_code & 0x3FF) << 10) | (second_code & 0x3FF));
    } else {
        sequence_length = 6;
        codepoint = first_code;
    }

    if (codepoint < 0x80) utf8_length = 1;
    else if (codepoint < 0x800) { utf8_length = 2; first_byte_mark = 0xC0; }
    else if (codepoint < 0x10000) { utf8_length = 3; first_byte_mark = 0xE0; }
    else if (codepoint <= 0x10FFFF) { utf8_length = 4; first_byte_mark = 0xF0; }
    else goto fail;

    for (utf8_position = (unsigned char)(utf8_length - 1); utf8_position > 0; utf8_position--) {
        (*output_pointer)[utf8_position] = (unsigned char)((codepoint | 0x80) & 0xBF);
        codepoint >>= 6;
    }
    if (utf8_length > 1) (*output_pointer)[0] = (unsigned char)((codepoint | first_byte_mark) & 0xFF);
    else (*output_pointer)[0] = (unsigned char)(codepoint & 0x7F);
    *output_pointer += utf8_length;
    return sequence_length;

fail:
    return 0;
}

static cJSON_bool parse_string(cJSON * const item, parse_buffer * const input_buffer) {
    const unsigned char *input_pointer = buffer_at_offset(input_buffer) + 1;
    const unsigned char *input_end = buffer_at_offset(input_buffer) + 1;
    unsigned char *output_pointer = NULL;
    unsigned char *output = NULL;

    if (buffer_at_offset(input_buffer)[0] != '\"') goto fail;

    {
        size_t allocation_length = 0;
        size_t skipped_bytes = 0;
        while (((size_t)(input_end - input_buffer->content) < input_buffer->length) && (*input_end != '\"')) {
            if (input_end[0] == '\\') {
                if ((size_t)(input_end + 1 - input_buffer->content) >= input_buffer->length) goto fail;
                skipped_bytes++;
                input_end++;
            }
            input_end++;
        }
        if (((size_t)(input_end - input_buffer->content) >= input_buffer->length) || (*input_end != '\"')) goto fail;
        allocation_length = (size_t) (input_end - buffer_at_offset(input_buffer)) - skipped_bytes;
        output = (unsigned char*)input_buffer->hooks.allocate(allocation_length + sizeof(""));
        if (output == NULL) goto fail;
    }

    output_pointer = output;
    while (input_pointer < input_end) {
        if (*input_pointer != '\\') {
            *output_pointer++ = *input_pointer++;
        } else {
            unsigned char sequence_length = 2;
            if ((input_end - input_pointer) < 1) goto fail;
            switch (input_pointer[1]) {
                case 'b': *output_pointer++ = '\b'; break;
                case 'f': *output_pointer++ = '\f'; break;
                case 'n': *output_pointer++ = '\n'; break;
                case 'r': *output_pointer++ = '\r'; break;
                case 't': *output_pointer++ = '\t'; break;
                case '\"': case '\\': case '/': *output_pointer++ = input_pointer[1]; break;
                case 'u':
                    sequence_length = utf16_literal_to_utf8(input_pointer, input_end, &output_pointer);
                    if (sequence_length == 0) goto fail;
                    break;
                default: goto fail;
            }
            input_pointer += sequence_length;
        }
    }
    *output_pointer = '\0';
    item->type = cJSON_String;
    item->valuestring = (char*)output;
    input_buffer->offset = (size_t) (input_end - input_buffer->content);
    input_buffer->offset++;
    return true;

fail:
    if (output != NULL) {
        input_buffer->hooks.deallocate(output);
    }
    if (input_pointer != NULL) {
        input_buffer->offset = (size_t)(input_pointer - input_buffer->content);
    }
    return false;
}

static parse_buffer *buffer_skip_whitespace(parse_buffer * const buffer) {
    if ((buffer == NULL) || (buffer->content == NULL)) return NULL;
    if (cannot_access_at_index(buffer, 0)) return buffer;
    while (can_access_at_index(buffer, 0) && (buffer_at_offset(buffer)[0] <= 32)) buffer->offset++;
    if (buffer->offset == buffer->length) buffer->offset--;
    return buffer;
}

static parse_buffer *skip_utf8_bom(parse_buffer * const buffer) {
    if ((buffer == NULL) || (buffer->content == NULL) || (buffer->offset != 0)) return NULL;
    if (can_access_at_index(buffer, 4) && (strncmp((const char*)buffer_at_offset(buffer), "\xEF\xBB\xBF", 3) == 0)) {
        buffer->offset += 3;
    }
    return buffer;
}

static cJSON_bool parse_value(cJSON * const item, parse_buffer * const input_buffer);
static cJSON_bool parse_array(cJSON * const item, parse_buffer * const input_buffer);
static cJSON_bool parse_object(cJSON * const item, parse_buffer * const input_buffer);

CJSON_PUBLIC(cJSON *) cJSON_Parse(const char *value) {
    parse_buffer buffer = { 0, 0, 0, 0, { 0, 0, 0 } };
    cJSON *item = NULL;

    global_error.json = NULL;
    global_error.position = 0;

    if (value == NULL || strlen(value) == 0) goto fail;

    buffer.content = (const unsigned char*)value;
    buffer.length = strlen(value) + sizeof("");
    buffer.offset = 0;
    buffer.hooks = global_hooks;

    item = cJSON_New_Item(&global_hooks);
    if (item == NULL) goto fail;

    if (!parse_value(item, buffer_skip_whitespace(skip_utf8_bom(&buffer)))) goto fail;

    return item;

fail:
    if (item != NULL) cJSON_Delete(item);
    if (value != NULL) {
        error local_error;
        local_error.json = (const unsigned char*)value;
        local_error.position = 0;
        if (buffer.offset < buffer.length) local_error.position = buffer.offset;
        else if (buffer.length > 0) local_error.position = buffer.length - 1;
        global_error = local_error;
    }
    return NULL;
}

static cJSON_bool parse_value(cJSON * const item, parse_buffer * const input_buffer) {
    if ((input_buffer == NULL) || (input_buffer->content == NULL)) return false;

    if (can_read(input_buffer, 4) && (strncmp((const char*)buffer_at_offset(input_buffer), "null", 4) == 0)) {
        item->type = cJSON_NULL;
        input_buffer->offset += 4;
        return true;
    }
    if (can_read(input_buffer, 5) && (strncmp((const char*)buffer_at_offset(input_buffer), "false", 5) == 0)) {
        item->type = cJSON_False;
        input_buffer->offset += 5;
        return true;
    }
    if (can_read(input_buffer, 4) && (strncmp((const char*)buffer_at_offset(input_buffer), "true", 4) == 0)) {
        item->type = cJSON_True;
        item->valueint = 1;
        input_buffer->offset += 4;
        return true;
    }
    if (can_access_at_index(input_buffer, 0) && (buffer_at_offset(input_buffer)[0] == '\"')) {
        return parse_string(item, input_buffer);
    }
    if (can_access_at_index(input_buffer, 0) && ((buffer_at_offset(input_buffer)[0] == '-') || ((buffer_at_offset(input_buffer)[0] >= '0') && (buffer_at_offset(input_buffer)[0] <= '9')))) {
        return parse_number(item, input_buffer);
    }
    if (can_access_at_index(input_buffer, 0) && (buffer_at_offset(input_buffer)[0] == '[')) {
        return parse_array(item, input_buffer);
    }
    if (can_access_at_index(input_buffer, 0) && (buffer_at_offset(input_buffer)[0] == '{')) {
        return parse_object(item, input_buffer);
    }
    return false;
}

static cJSON_bool parse_array(cJSON * const item, parse_buffer * const input_buffer) {
    cJSON *head = NULL;
    cJSON *current_item = NULL;

    if (input_buffer->depth >= CJSON_NESTING_LIMIT) return false;
    input_buffer->depth++;

    if (buffer_at_offset(input_buffer)[0] != '[') goto fail;
    input_buffer->offset++;
    buffer_skip_whitespace(input_buffer);
    if (can_access_at_index(input_buffer, 0) && (buffer_at_offset(input_buffer)[0] == ']')) goto success;
    if (cannot_access_at_index(input_buffer, 0)) { input_buffer->offset--; goto fail; }
    input_buffer->offset--;

    do {
        cJSON *new_item = cJSON_New_Item(&(input_buffer->hooks));
        if (new_item == NULL) goto fail;

        if (head == NULL) {
            current_item = head = new_item;
        } else {
            current_item->next = new_item;
            new_item->prev = current_item;
            current_item = new_item;
        }

        input_buffer->offset++;
        buffer_skip_whitespace(input_buffer);
        if (!parse_value(current_item, input_buffer)) goto fail;
        buffer_skip_whitespace(input_buffer);
    } while (can_access_at_index(input_buffer, 0) && (buffer_at_offset(input_buffer)[0] == ','));

    if (cannot_access_at_index(input_buffer, 0) || buffer_at_offset(input_buffer)[0] != ']') goto fail;

success:
    input_buffer->depth--;
    if (head != NULL) head->prev = current_item;
    item->type = cJSON_Array;
    item->child = head;
    input_buffer->offset++;
    return true;

fail:
    if (head != NULL) cJSON_Delete(head);
    return false;
}

static cJSON_bool parse_object(cJSON * const item, parse_buffer * const input_buffer) {
    cJSON *head = NULL;
    cJSON *current_item = NULL;

    if (input_buffer->depth >= CJSON_NESTING_LIMIT) return false;
    input_buffer->depth++;

    if (cannot_access_at_index(input_buffer, 0) || (buffer_at_offset(input_buffer)[0] != '{')) goto fail;
    input_buffer->offset++;
    buffer_skip_whitespace(input_buffer);
    if (can_access_at_index(input_buffer, 0) && (buffer_at_offset(input_buffer)[0] == '}')) goto success;
    if (cannot_access_at_index(input_buffer, 0)) { input_buffer->offset--; goto fail; }
    input_buffer->offset--;

    do {
        cJSON *new_item = cJSON_New_Item(&(input_buffer->hooks));
        if (new_item == NULL) goto fail;

        if (head == NULL) {
            current_item = head = new_item;
        } else {
            current_item->next = new_item;
            new_item->prev = current_item;
            current_item = new_item;
        }

        if (cannot_access_at_index(input_buffer, 1)) goto fail;
        input_buffer->offset++;
        buffer_skip_whitespace(input_buffer);
        if (!parse_string(current_item, input_buffer)) goto fail;
        buffer_skip_whitespace(input_buffer);

        current_item->string = current_item->valuestring;
        current_item->valuestring = NULL;

        if (cannot_access_at_index(input_buffer, 0) || (buffer_at_offset(input_buffer)[0] != ':')) goto fail;
        input_buffer->offset++;
        buffer_skip_whitespace(input_buffer);
        if (!parse_value(current_item, input_buffer)) goto fail;
        buffer_skip_whitespace(input_buffer);
    } while (can_access_at_index(input_buffer, 0) && (buffer_at_offset(input_buffer)[0] == ','));

    if (cannot_access_at_index(input_buffer, 0) || (buffer_at_offset(input_buffer)[0] != '}')) goto fail;

success:
    input_buffer->depth--;
    if (head != NULL) head->prev = current_item;
    item->type = cJSON_Object;
    item->child = head;
    input_buffer->offset++;
    return true;

fail:
    if (head != NULL) cJSON_Delete(head);
    return false;
}

CJSON_PUBLIC(int) cJSON_GetArraySize(const cJSON *array) {
    cJSON *child = NULL;
    size_t size = 0;
    if (array == NULL) return 0;
    child = array->child;
    while(child != NULL) { size++; child = child->next; }
    return (int)size;
}

static cJSON* get_array_item(const cJSON *array, size_t index) {
    cJSON *current_child = NULL;
    if (array == NULL) return NULL;
    current_child = array->child;
    while ((current_child != NULL) && (index > 0)) { index--; current_child = current_child->next; }
    return current_child;
}

CJSON_PUBLIC(cJSON *) cJSON_GetArrayItem(const cJSON *array, int index) {
    if (index < 0) return NULL;
    return get_array_item(array, (size_t)index);
}

static int case_insensitive_strcmp(const unsigned char *string1, const unsigned char *string2) {
    if ((string1 == NULL) || (string2 == NULL)) return 1;
    if (string1 == string2) return 0;
    for(; tolower(*string1) == tolower(*string2); (void)string1++, string2++) {
        if (*string1 == '\0') return 0;
    }
    return tolower(*string1) - tolower(*string2);
}

static cJSON *get_object_item(const cJSON * const object, const char * const name, const cJSON_bool case_sensitive) {
    cJSON *current_element = NULL;
    if ((object == NULL) || (name == NULL)) return NULL;
    current_element = object->child;
    if (case_sensitive) {
        while ((current_element != NULL) && (current_element->string != NULL) && (strcmp(name, current_element->string) != 0)) {
            current_element = current_element->next;
        }
    } else {
        while ((current_element != NULL) && (case_insensitive_strcmp((const unsigned char*)name, (const unsigned char*)(current_element->string)) != 0)) {
            current_element = current_element->next;
        }
    }
    if ((current_element == NULL) || (current_element->string == NULL)) return NULL;
    return current_element;
}

CJSON_PUBLIC(cJSON *) cJSON_GetObjectItem(const cJSON * const object, const char * const string) {
    return get_object_item(object, string, false);
}

CJSON_PUBLIC(cJSON *) cJSON_GetObjectItemCaseSensitive(const cJSON * const object, const char * const string) {
    return get_object_item(object, string, true);
}

// Funciones de verificación de tipo
CJSON_PUBLIC(cJSON_bool) cJSON_IsInvalid(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Invalid; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsFalse(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xFF) == cJSON_False; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsTrue(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xff) == cJSON_True; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsBool(const cJSON * const item) { return (item == NULL) ? false : (item->type & (cJSON_True | cJSON_False)) != 0; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsNull(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xFF) == cJSON_NULL; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsNumber(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Number; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsString(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xFF) == cJSON_String; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsArray(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Array; }
CJSON_PUBLIC(cJSON_bool) cJSON_IsObject(const cJSON * const item) { return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Object; }

// Funciones de creación
CJSON_PUBLIC(cJSON *) cJSON_CreateNull(void) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if(item) item->type = cJSON_NULL;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateTrue(void) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if(item) item->type = cJSON_True;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateFalse(void) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if(item) item->type = cJSON_False;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateBool(cJSON_bool boolean) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if(item) item->type = boolean ? cJSON_True : cJSON_False;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateNumber(double num) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if(item) {
        item->type = cJSON_Number;
        item->valuedouble = num;
        if (num >= INT_MAX) item->valueint = INT_MAX;
        else if (num <= (double)INT_MIN) item->valueint = INT_MIN;
        else item->valueint = (int)num;
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateString(const char *string) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if(item) {
        item->type = cJSON_String;
        item->valuestring = (char*)cJSON_strdup((const unsigned char*)string, &global_hooks);
        if(!item->valuestring) { cJSON_Delete(item); return NULL; }
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateArray(void) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if(item) item->type=cJSON_Array;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateObject(void) {
    cJSON *item = cJSON_New_Item(&global_hooks);
    if (item) item->type = cJSON_Object;
    return item;
}

// Funciones de adición
static void suffix_object(cJSON *prev, cJSON *item) {
    prev->next = item;
    item->prev = prev;
}

static cJSON_bool add_item_to_array(cJSON *array, cJSON *item) {
    cJSON *child = NULL;
    if ((item == NULL) || (array == NULL) || (array == item)) return false;
    child = array->child;
    if (child == NULL) {
        array->child = item;
        item->prev = item;
        item->next = NULL;
    } else {
        if (child->prev) {
            suffix_object(child->prev, item);
            array->child->prev = item;
        }
    }
    return true;
}

CJSON_PUBLIC(cJSON_bool) cJSON_AddItemToArray(cJSON *array, cJSON *item) {
    return add_item_to_array(array, item);
}

static cJSON_bool add_item_to_object(cJSON * const object, const char * const string, cJSON * const item, const internal_hooks * const hooks) {
    char *new_key = NULL;
    int new_type = cJSON_Invalid;

    if ((object == NULL) || (string == NULL) || (item == NULL) || (object == item)) return false;

    new_key = (char*)cJSON_strdup((const unsigned char*)string, hooks);
    if (new_key == NULL) return false;
    new_type = item->type & ~cJSON_StringIsConst;

    if (!(item->type & cJSON_StringIsConst) && (item->string != NULL)) {
        hooks->deallocate(item->string);
    }
    item->string = new_key;
    item->type = new_type;
    return add_item_to_array(object, item);
}

CJSON_PUBLIC(cJSON_bool) cJSON_AddItemToObject(cJSON *object, const char *string, cJSON *item) {
    return add_item_to_object(object, string, item, &global_hooks);
}

// Función de comparación (conservada)
static cJSON_bool compare_double(double a, double b) {
    double maxVal = fabs(a) > fabs(b) ? fabs(a) : fabs(b);
    return (fabs(a - b) <= maxVal * DBL_EPSILON);
}

CJSON_PUBLIC(cJSON_bool) cJSON_Compare(const cJSON * const a, const cJSON * const b, const cJSON_bool case_sensitive) {
    if ((a == NULL) || (b == NULL) || ((a->type & 0xFF) != (b->type & 0xFF))) return false;

    if (a == b) return true;

    switch (a->type & 0xFF) {
        case cJSON_False:
        case cJSON_True:
        case cJSON_NULL:
            return true;

        case cJSON_Number:
            return compare_double(a->valuedouble, b->valuedouble);

        case cJSON_String:
        case cJSON_Raw:
            if ((a->valuestring == NULL) || (b->valuestring == NULL)) return false;
            return strcmp(a->valuestring, b->valuestring) == 0;

        case cJSON_Array: {
            cJSON *a_element = a->child;
            cJSON *b_element = b->child;
            for (; (a_element != NULL) && (b_element != NULL);) {
                if (!cJSON_Compare(a_element, b_element, case_sensitive)) return false;
                a_element = a_element->next;
                b_element = b_element->next;
            }
            return (a_element == b_element);
        }

        case cJSON_Object: {
            cJSON *a_element = NULL;
            cJSON *b_element = NULL;
            for (a_element = a->child; a_element != NULL; a_element = a_element->next) {
                b_element = get_object_item(b, a_element->string, case_sensitive);
                if (b_element == NULL) return false;
                if (!cJSON_Compare(a_element, b_element, case_sensitive)) return false;
            }
            for (b_element = b->child; b_element != NULL; b_element = b_element->next) {
                a_element = get_object_item(a, b_element->string, case_sensitive);
                if (a_element == NULL) return false;
                if (!cJSON_Compare(b_element, a_element, case_sensitive)) return false;
            }
            return true;
        }

        default:
            return false;
    }
}

// Memoria
CJSON_PUBLIC(void *) cJSON_malloc(size_t size) {
    return global_hooks.allocate(size);
}

CJSON_PUBLIC(void) cJSON_free(void *object) {
    global_hooks.deallocate(object);
}
