#define JSMN_STATIC
#define CGLTF_IMPLEMENTATION
#define JSMN_PARENT_LINKS //fuck need?
#include "jsmn.h"

#include "globals.h"

#include <stdio.h>   // FILE etc in read_file 
#include <stdint.h>
#include <string.h>

// #include <stdlib.h>

#define MAX_NAME_LENGHT 20
#define MAX_PRIMITIVES 1
#define MAX_MESHES 1

#define MAX_ACCESSORS 3
#define MAX_BUFFERVIEWS 3
#define MAX_BUFFERS 1

/// fuck all structs unitiialized!
/// fuck we read the whole file. we don't have to read all the binary parts 

/// fuck that one could be shared
void read_file(const char *fn, size_t *sze, char **ret) {
    FILE *f     = fopen(fn, "rb");

    fseek(f, 0, SEEK_END);
    *sze = ftell(f);
    fseek(f, 0, SEEK_SET);

    *ret = (char*) malloc( (*sze)* sizeof(*ret) );

    dbg("reading %lu byte from %s\n", *sze, fn);
    if ( *sze != fread(*ret, sizeof(char), *sze, f) )
        err_exit("error reading file %s\n", fn);

    fclose(f);
}

void printtype(jsmntype_t typ) {
    switch (typ) {
    case JSMN_OBJECT:
        printf(" OBJECT "); break;
    case JSMN_ARRAY:
        printf(" ARRAY "); break;
    case JSMN_STRING:
        printf(" STRING "); break;
    case JSMN_PRIMITIVE:
        printf(" PRIMITIVE "); break;
    case JSMN_UNDEFINED:
    default:
        printf(" UNDEFINED ");
    }
} 

static int jsontoi(jsmntok_t tok, const char *str) {
    int ret = 0;
    const char *c0 = str+tok.start;
    int s = 1;
    if (*c0 == '-') {
        s = -1;
        c0++;
    }

    const char *c = str+tok.end-1;
    int z=1;
    for(;c>=c0; c--, z*=10) ret +=(*c - '0')*z;
    return ret*s;
};

/// fuck try molle's function and use it :)
static int mojsontoi(jsmntok_t tok, const char *str) {
    int s = tok.start;
    int ret = 0;
    int sign = 1;
    if (*str == '-') {
        sign = -1;
        s++;
    }
    while (s<tok.end) ret += ret*10 + (str[s++] - '0');

    return ret*sign;
};

static void printok(jsmntok_t tok, const char *jstring) {
    printtype(tok.type);

    printf("start %d, end %d, children %d ", tok.start, tok.end, tok.size);

    printf(" parent %d ", tok.parent);
    printf("  %.*s \n", tok.end - tok.start, jstring +tok.start);
}

typedef struct {
    int POSITION;
    int NORMAL;
    int TANGENT;
    int TEXCOORD_n; /// fuck what about the n. oh man. can it even be 2 digits?
    int COLOR_n;
    int JOINTS_n;
    int WEIGHTS_n;
} Attributes;

void print_attributes(Attributes a) {
    printf(" Attributes: ");
    printf(" POSITION %d, NORMAL %d, TANGENT %d, TEXCOORD_n %d, COLOR_n %d, JOINTS_n %d, WEIGHTS_n %d",
             a.POSITION, a.NORMAL, a.TANGENT, a.TEXCOORD_n, a.COLOR_n, a.JOINTS_n, a.WEIGHTS_n);
}

/// the token iterator, tit, is supposed to point at the token
/// corresponding to the start of an attribute json object
jsmntok_t *parse_attributes( jsmntok_t *tit, const char *jstring,
                             Attributes *ret )
{
    int n = tit->size;
    printf("parse_attributes there are %d attribute tokens\n", n);
    tit++;  //unpack the object

    for(;n--;) {

        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

        if (!strncmp(key, "POSITION", len)) {
            printf(" .. POSITION");
            ret->POSITION = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "NORMAL", len)) {
            printf(" .. normal");
            ret->NORMAL = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "TANGENT", len)) {
            printf(" .. tangent");
            ret->TANGENT = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "TEXCOORD_", len-1)) { /// fuck what about the index at the end of the name
            printf(" .. tex\n");
            ret->TEXCOORD_n = jsontoi(*tit, jstring);
            tit++;
        }
        else {
            printf(" .. else\n");
        /// fuck how to make sure we return form within the object
        }
    }
    return tit;
}

typedef struct {
    int indices;
    Attributes attributes;
    int material; // we don't use it
    int mode;     // we don't use it
} Primitive;

void print_primitive(Primitive p) {
    printf("Primitives\n");
    printf("indices %d ", p.indices);
    print_attributes(p.attributes);
}

jsmntok_t *parse_primitive( jsmntok_t *tit, const char *jstring,
                            Primitive *ret )
{
    printf("parse_primitive, ");
    int n = tit->size;
    printf("there are %d primitive tokens\n", n);
    tit++;  //unpack the object

    for(;n--;) {
        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

        if (!strncmp(key, "attributes", len)) {
            tit = parse_attributes(tit, jstring, &ret->attributes);
        }
        else if (!strncmp(key, "indices", len)) {
            printf("       parse indices\n");
            ret->indices = jsontoi(*tit, jstring); /// fuck change it to return pointer like the other functions
            tit++;
        }
        else if (!strncmp(key, "material", len)) {
            printf("       parse material --- not implemented ");
            tit++;
        }
        else if (!strncmp(key, "mode", len)) {
            printf("       parse mode --- not pimplemented ");
            tit++;
        }
    }
    return tit;
}

#define parse_array_body(PARSEFUN, MAXDINGS)                                \
{                                                                           \
    *n_ret = tit->size;                                                     \
    printf("   "#PARSEFUN"s into array we have %d array tokens\n", *n_ret); \
    tit++;                                                                  \
    if (*n_ret > MAXDINGS) err_exit("\ntoo many #PARSEFUN\n");              \
    for (int n = *n_ret;n--;) {                                             \
        PARSEFUN(tit, jstring, &ret[n]);                                    \
    }                                                                       \
    return tit;                                                             \
}                                                                           \

/// the token iterator, tit, is supposed to point at the token
/// corresponding to the start of an attribute json object
jsmntok_t *parse_primitives( jsmntok_t *tit, const char *jstring,
                             int *n_ret, Primitive *ret )
{
   parse_array_body(parse_primitive, MAX_PRIMITIVES)
}

typedef struct {
    char name[MAX_NAME_LENGHT];
    int n_primitives;
    Primitive primitives[MAX_PRIMITIVES];
} Mesh;

void parse_mesh( jsmntok_t *tit, const char *jstring,
                 Mesh *mesh) 
{
    int n = tit->size;
    printf("   parse_mesh, there are %d mesh tokens\n", n);
    tit++;  //unpack the object

    for(;n--;) {
        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

        if (!strncmp(key, "name", len)) {
            const char* mesh_name = &jstring[tit->start];
            int len = tit->end - tit->start;

            if(len>MAX_NAME_LENGHT) err_exit("ooh nooo");
            memcpy(&mesh->name, mesh_name, len);

            tit++;
        }
        else if (!strncmp(key, "primitives", len)) {
            // fuck not called
//             printf(".. in primitives");
//             printok(*tit, jstring);

            parse_primitives(tit, jstring,
                             &mesh->n_primitives, mesh->primitives);
        }
    }
}

/// the tok iterartor, tit, is advanced throughout these functions
/// it is supposed to point to the token that corresponds to the 
/// array of meshes.
jsmntok_t *parse_meshes( jsmntok_t *tit, const char *jstring,
                         int *n_ret, Mesh *ret )
{
    parse_array_body(parse_mesh, MAX_MESHES)   
}
  

typedef struct {
} Accessor;
typedef struct {
} BufferView;

typedef struct {
    int byteLength;
} Buffer;

void parse_buffer(jsmntok_t *tit, const char *jstring,
                  Buffer *ret)
{
    printf("parse_buffer\n");
    // we assume validity and parse directly just the value of 1st key
    tit++;
    ret->byteLength = jsontoi(*tit, jstring);
    tit++;
}

jsmntok_t *parse_buffers( jsmntok_t *tit, const char *jstring,
                          int *n_ret, Buffer *ret )
{
    parse_array_body(parse_buffer, MAX_BUFFERS)
}

typedef struct {
    int n_meshes;
    Mesh meshes[MAX_MESHES];
    // Asset asset;
    // Scene scene;
    // Scenes scenes
    // Nodes nodes
    // Materials materials
    // Meshes meshes
    int n_accessors;   Accessor accessors[MAX_ACCESSORS];
    int n_bufferViews; BufferView bufferViews[MAX_BUFFERVIEWS];
    int n_buffers;     Buffer buffers[MAX_BUFFERS];
} Gltf;

void parse_bufferViews(jsmntok_t *tit, const char *jstring,
                       int *n_ret, BufferView *ret)
{
}

void parse_accessors(jsmntok_t *tit, const char *jstring,
                     int *n_ret, Accessor *ret)
{
}

void parse_gltf( jsmntok_t *tit, const char *jstring,
                 Gltf *gltf )
{
    printf("parse_gltf, ");
    int n = tit->size;
    printf("there are %d gltf tokens\n", n);
    tit++;  //unpack the object

    for(;n--;)  {
        printf("n %d ", n);
        printok(*tit, jstring);

        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

        if      (!strncmp(key, "meshes", len)) {
            parse_meshes(tit, jstring, &(gltf->n_meshes), gltf->meshes);
        }
        else if (!strncmp(key, "buffers", len)) {
            parse_buffers(tit, jstring, &(gltf->n_buffers), gltf->buffers);
        }
//         else if (!strncmp(key, "bufferViews", len)) {
//             parse_bufferViews(tit, jstring, &(gltf->n_bufferViews), gltf->bufferViews);
//         }
//         else if (!strncmp(key, "accessors", len)) {
//             parse_accessors(tit, jstring, &(gltf->n_accessors), gltf->accessors);
//         }
//         else {
            tit++; // advance from the current key

            /// fast forward to next key, recognized by being direct child of 0th token
            while(tit->parent != 0) {printf(".");tit++;};
            //// after last line we point at next key. 
            /// outer for loop will advance 1 further so we are too far -> hence the --
//             tit--; //fuck repair this uglyness:w
            printf("\n");
//         }
    }
}

int main(void) {
    char *raw; size_t rawsize;
    read_file("models/untitled.glb", &rawsize, &raw);

    //     uint32_t *header = (uint32_t *) raw;
    //     uint32_t version = header[1];
    //     uint32_t len     = header[2];
    //     printf("%u %u %lu\n", version, len,rawsize);

    uint32_t *json_header = ((uint32_t *) raw) +3;
    uint32_t json_sze  = json_header[0];
    uint32_t json_type = json_header[1];

    printf("json_sze %u, json type %.*s \n\n", json_sze, 4, (char *) &json_type);

    char *jstring = raw + (5*sizeof(uint32_t)); // 3 ints header + 2 ints json header
//     printf("%.*s", json_sze, jstring);

    /// fuck we generally have more than one chunk
    uint32_t *bin_header = (uint32_t *) (jstring + json_sze);
    uint32_t bin_sze  = bin_header[0];
    uint32_t bin_type = bin_header[1];
    char *dat = 2*sizeof(uint32_t) + jstring + json_sze ;
    printf("bin_sze %u, bin type %.*s \n\n", bin_sze, 4, (char *) &bin_type);
//     printf("%.*s", json_sze, jstring);

    jsmn_parser p;
    int N = 500;
    jsmntok_t tokens[N]; /* We expect no more than N JSON tokens */

    jsmn_init(&p);

    int n_tokens = jsmn_parse(&p, jstring, json_sze, tokens, N); // "s" is the char array holding the json c
    dbg(" n_tokens %d\n", n_tokens);
//     err_exit(n_tokens<N);

    jsmntok_t *meshes_tok;
    jsmntok_t *buffer_tok;
    jsmntok_t *bufferViews_tok;
    jsmntok_t *accessors_tok;

    jsmntok_t *tit = tokens;

    Gltf gltf; /// fuck this is return val

    parse_gltf(tit, jstring, &gltf);

    switch (n_tokens) {
    case JSMN_ERROR_INVAL:
        dbg(" JSMN_ERROR_INVAL ");
        break;
    case JSMN_ERROR_NOMEM:
        dbg(" JSMN_ERROR_NOMEM ");
        break;
    case JSMN_ERROR_PART:
        dbg(" JSMN_ERROR_PART ");
        break;
    default:
        dbg(" read it\n");
    }
    
    return 0;
}

