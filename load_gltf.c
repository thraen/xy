#define JSMN_STATIC
#define CGLTF_IMPLEMENTATION
#define JSMN_PARENT_LINKS //fuck need?
#include "jsmn.h"

#include "globals.h"

#include <stdio.h>   // FILE etc in read_file 
#include <stdint.h>
// #include <string.h>

#include <math.h> // pow <- fuck we can do without1
// #include <stdlib.h>

// void read_gltfb_raw( const char *fn,
//                      size_t *sze, char **ret,
//                      char **header,
//                      size_t *json_sze, char **jstring,
//                      size_t *bin_sze,  char **bin_part )
// {
//     FILE *f     = fopen(fn, "rb");

//     fseek(f, 0, SEEK_END);
//     *sze = ftell(f);
//     fseek(f, 0, SEEK_SET);

//     *ret = (char*) malloc( (*sze)* sizeof(*ret) );

//     dbg("reading %lu byte from %s\n", *sze, fn);
//     if ( *sze != fread(*ret, sizeof(char), *sze, f) )
//         err_exit("error reading file %s\n", fn);
//     fclose(f);
// }

/// fuck all structs unitiialized!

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
    int l = tok.end - tok.start;
    int ret = 0;
    const char *c0 = str+tok.start;
    int s = 1;
    if (*c0 == '-') {
        s = -1;
        c0++;
    }

    const char *c = str+tok.end-1;
    int z=1;
    for(;c>=c0; c--, z*=10) {
        int d = *c - '0';
        ret +=d*z;
    }
    return ret*s;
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
jsmntok_t *parse_attributes( const jsmntok_t *tit, const char *jstring,
                             Attributes *ret )
{
    int n = tit->size;
    printf("       parse_attributes there are %d attribute tokens\n", n);
    tit++;  //unpack the object

    for(;n--;) {

        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;

        tit++;
        if (!strncmp(key, "POSITION", len)) {
            ret->POSITION = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "NORMAL", len)) {
            ret->NORMAL = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "TANGENT", len)) {
            ret->TANGENT = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "TEXCOORD_", len-1)) {
            ret->TEXCOORD_n = jsontoi(*tit, jstring);
            tit++;
        }
        else {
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

jsmntok_t *parse_primitive( const jsmntok_t *tit, const char *jstring,
                            Primitive *ret )
{
    printf("   parse_primitive, ");
    int n = tit->size;
    printf("   there are %d primitive tokens\n", n);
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
            ret->indices = jsontoi(*tit, jstring);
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

// #define parse_array(tit, jstring, parsefun, retp) {}

/// the token iterator, tit, is supposed to point at the token
/// corresponding to the start of an attribute json object
jsmntok_t *parse_primitives( const jsmntok_t *tit, const char *jstring,
                             int *n_ret, Primitive *ret ) {
    printf("  parse_primitives, ");
    /// it's an array of att
    int n = tit->size;

    printf("   there are %d primitives array tokens\n", n);
    /// unpack the array
    tit++;

    for (;n--;) {
        Primitive p;
        jsmntok_t *newtit = parse_primitive(tit, jstring, &p);
    }

    return tit;
}

typedef struct {
    char mesh_name[20];
} Meshes;

/// the tok iterartor, tit, is advanced throughout these functions
/// it is supposed to point to the token that corresponds to the 
/// array of meshes.
void parse_meshes( jsmntok_t *tit, const char *jstring,
                   Meshes *ret )
{
    char *mesh_name;
    /// meshes entry is an array of mesh dicts
    int n_meshes = tit->size;
    int c=0;
    printf("parse meshes: we have %dmeshes\n", tit->size);

    /// tit is supposed to point to the array token. unpack the array
    /// we now point to the first elemnt of the array, a dict (aka object)
    tit++;

    printok(*tit, jstring);

    for (int c=n_meshes; c--; tit++)  { // advance tit through the mesh dict object

        int n_mesh_toks = tit->size;
        printf(" there are %d mesh object tokens\n", n_mesh_toks);
        tit++;  //unpack the object

        for (int mesh_tokc = n_mesh_toks; mesh_tokc--;) {
//             printf("arsch mesh_tokc %d\n", mesh_tokc);
//             printok(*tit, jstring);

            /// there are only 2 choices for keys here: 
            const char *key = &jstring[tit->start];
            size_t len = tit->end - tit->start;
            tit++;

            if (!strncmp(key, "name", len)) {
                const char* mesh_name = &jstring[tit->start];
                int len = tit->end - tit->start;
                if(len>20) err_exit("ooh nooo");
                memcpy(&ret->mesh_name, mesh_name, len);
                printf(" great success. the mesh name is %.*s\n", len, mesh_name);
                tit++;
            }
            else if (!strncmp(key, "primitives", len)) {
                printf(".. in primitives");
                printok(*tit, jstring);
                
                int n_primitives;
                Primitive *p;
                parse_primitives(tit, jstring, &n_primitives, p);
            }

        }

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

//     printok(*tit, jstring);
    tit++; // skip the 0-parent 

    for(int c=n_tokens;c--;tit++)  {

//         printok(*tit, jstring);
        if (tit->type == JSMN_STRING && tit->parent == 0 ) {

            /// this is not necessarily a key. it could be also a value at this point
            /// but we assume, we got a good gltf-string and the key values we are interested
            /// in should not as value
            char *key = &jstring[tit->start];
            size_t len = tit->end - tit->start;

            if      (!strncmp(key, "meshes", len)) {
                meshes_tok = tit+1;
                Meshes mesh_dat; /// fuck this should be array
                parse_meshes(meshes_tok, jstring, &mesh_dat);
//                 printok(*tit, jstring);
//                 printok(*(tit+1), jstring);
            }
            else if (!strncmp(key, "buffers", len)) {
                buffer_tok = tit+1;
//                 printok(*tit, jstring);
//                 printok(*(tit+1), jstring);
            }
            else if (!strncmp(key, "bufferViews", len)) {
                bufferViews_tok = tit+1;
//                 printok(*tit, jstring);
//                 printok(*(tit+1), jstring);
            }
            else if (!strncmp(key, "accessors", len)) {
                accessors_tok = tit+1;
//                 printok(*tit, jstring);
//                 printok(*(tit+1), jstring);
            }

//             printf("\n");
        }

//         accessors

    }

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

