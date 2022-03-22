#define JSMN_STATIC
#define JSMN_PARENT_LINKS
#include "jsmn.h"

#include "globals.h"

#undef DBG
#define DBG 1

#include <stdio.h>   // FILE etc in read_file 
#include <stdint.h>
#include <string.h>

#define MAX_NAME_LENGHT 20
#define MAX_PRIMITIVES 1
#define MAX_MESHES 1

#define MAX_ACCESSORS 4 // fuck there are as many accessors as buffer views, no?
#define MAX_BUFFERVIEWS 4
#define MAX_BUFFERS 1

/// fuck all structs unitiialized!
/// fuck we read the whole file. we don't have to read all the binary parts 

/// fuck that one could be shared
static void read_file(const char *fn, size_t *sze, char **ret) {
    FILE *f;
    dbg("read_file %s\n", fn);
    exit_if(! (f = fopen(fn, "rb")) );

    fseek(f, 0, SEEK_END);
    *sze = ftell(f);
    fseek(f, 0, SEEK_SET);

    *ret = (char*) malloc( (*sze)* sizeof(*ret) );

    dbg("reading %lu byte from %s\n", *sze, fn);
    if ( *sze != fread(*ret, sizeof(char), *sze, f) )
        err_exit("error reading file %s\n", fn);

    fclose(f);
}

static void printoktyp(jsmntype_t typ) {
    switch (typ) {
    case JSMN_OBJECT:
        dbg(" OBJECT "); break;
    case JSMN_ARRAY:
        dbg(" ARRAY "); break;
    case JSMN_STRING:
        dbg(" STRING "); break;
    case JSMN_PRIMITIVE:
        dbg(" PRIMITIVE "); break;
    case JSMN_UNDEFINED:
    default:
        dbg(" UNDEFINED ");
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

/// fuck try molle's function and use it
// static int mojsontoi(jsmntok_t tok, const char *str) {
//     int s = tok.start;
//     int ret = 0;
//     int sign = 1;
//     if (*str == '-') {
//         sign = -1;
//         s++;
//     }
//     while (s<tok.end) ret += ret*10 + (str[s++] - '0');
//     return ret*sign;
// };

static void printok(jsmntok_t tok, const char *jstring) {
    printoktyp(tok.type);
    dbg("start %d, end %d, children %d ", tok.start, tok.end, tok.size);
    dbg(" parent %d ", tok.parent);
    dbg("  %.*s \n", tok.end - tok.start, jstring +tok.start);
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

static void print_attributes(Attributes a) {
    printf(" Attributes: ");
    printf(" POSITION %d, NORMAL %d, TANGENT %d, TEXCOORD_n %d, COLOR_n %d, JOINTS_n %d, WEIGHTS_n %d",
             a.POSITION, a.NORMAL, a.TANGENT, a.TEXCOORD_n, a.COLOR_n, a.JOINTS_n, a.WEIGHTS_n);
}

/// the token iterator, tit, is supposed to point at the token
/// corresponding to the start of an attribute json object
static
jsmntok_t *parse_attributes( jsmntok_t *tit, const char *jstring,
                             Attributes *ret )
{
    int n = tit->size;
//     printf("parse_attributes there are %d attribute tokens\n", n);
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
        else if (!strncmp(key, "TEXCOORD_", len-1)) { /// fuck what about the index at the end of the name
            ret->TEXCOORD_n = jsontoi(*tit, jstring);
            tit++;
        }
        else {
            err_exit(" .. fuck else\n");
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

static void print_primitive(Primitive p) {
    printf("Primitives\n");
    printf("indices %d ", p.indices);
    print_attributes(p.attributes);
}

static
jsmntok_t *parse_primitive( jsmntok_t *tit, const char *jstring,
                            Primitive *ret )
{
//     printf("parse_primitive, ");
    int n = tit->size;
//     printf("there are %d primitive tokens\n", n);
    tit++;  //unpack the object

    for(;n--;) {
        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

        if (!strncmp(key, "attributes", len)) {
            tit = parse_attributes(tit, jstring, &ret->attributes);
        }
        else if (!strncmp(key, "indices", len)) {
            ret->indices = jsontoi(*tit, jstring); /// fuck change it to return pointer like the other functions
            tit++;
        }
        else if (!strncmp(key, "material", len)) {
            tit++;
        }
        else if (!strncmp(key, "mode", len)) {
            tit++;
        }
        else {
            err_exit("poop");
            // fuck make sure we leave the struct with the tit!
        }
    }
    return tit;
}

#define PARSE_ARRAY_BODY(PARSEFUN, MAXDINGS)                                \
{                                                                           \
    *n_ret = tit->size;                                                     \
    /*printf(#PARSEFUN"s into array we have %d array tokens\n", *n_ret); */     \
    tit++;                                                                  \
    if (*n_ret > MAXDINGS) err_exit("\ntoo many #PARSEFUN\n");              \
    for (int n=*n_ret; n--;ret++) {                                         \
        tit = PARSEFUN(tit, jstring, ret);                                  \
    }                                                                       \
    return tit;                                                             \
}                                                                           \

/// the token iterator, tit, is supposed to point at the token
/// corresponding to the start of an attribute json object
static
jsmntok_t *parse_primitives( jsmntok_t *tit, const char *jstring,
                             int *n_ret, Primitive *ret )
{
    PARSE_ARRAY_BODY(parse_primitive, MAX_PRIMITIVES)
}

typedef struct {
    char name[MAX_NAME_LENGHT];
    int n_primitives;
    Primitive primitives[MAX_PRIMITIVES];
} Mesh;

static
jsmntok_t *parse_mesh( jsmntok_t *tit, const char *jstring,
                       Mesh *mesh )
{
    int n = tit->size;
//     printf("parse_mesh, there are %d mesh tokens\n", n);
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
            tit = parse_primitives(tit, jstring,
                                   &mesh->n_primitives, mesh->primitives);
        }
    }
    return tit;
}

/// the tok iterartor, tit, is advanced throughout these functions
/// it is supposed to point to the token that corresponds to the 
/// array of meshes.
static
jsmntok_t *parse_meshes( jsmntok_t *tit, const char *jstring,
                         int *n_ret, Mesh *ret )
{
    PARSE_ARRAY_BODY(parse_mesh, MAX_MESHES)
}
  
typedef float float3[3];
enum Type { SCALAR=1, VEC2=2, VEC3=3 }; /// enum index encodes dimension

static const char *type2str(enum Type t) {
    if (t==1) return "SCALAR"; else if (t==2) return "Vec2"; else return "Vec3";
}

static
jsmntok_t *parse_type( jsmntok_t *tit, const char *jstring,
                       enum Type *ret )
{
    char c = jstring[tit->end-1];
    switch(c) {
    case '2':
        *ret = VEC2; break;
    case '3':
        *ret = VEC3; break;
    case 'R':
        *ret = SCALAR; break;
    default:
        err_exit("lsajdlfjas;ofjwae;ofijaewf");
    }
    return ++tit;
}

#define _type5120  int8_t
#define _type5121  uint8_t
#define _type5122  int16_t
#define _type5123  uint16_t
#define _type5125  uint32_t
#define _type5126  float      //float           //32

typedef struct {
    int bufferView;
    int componentType;
    int count;
    float3 max;
    float3 min;
    enum Type type;
} Accessor;

static
void print_accessor(Accessor a) {
    printf("bufferView %d, componentType %d , count %d, type %s ",
            a.bufferView, a.componentType, a.count, type2str(a.type));
}

static
jsmntok_t *parse_accessor( jsmntok_t *tit, const char *jstring,
                           Accessor *ret )
{
    int n = tit->size;
//     printf("parse_accessor there are %d attribute tokens\n", n);
    tit++;  //unpack the object
    int titparent = tit->parent; //remember the parent

    for(;n--;) {
        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

//         printf("n %d key %.*s :", n, (int)len, key);
        printok(*tit, jstring);

        if (!strncmp(key, "bufferView", len)) {
            ret->bufferView = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "componentType", len)) {
            ret->componentType = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "count", len)) {
            ret->count = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "type", len)) {
            tit = parse_type(tit, jstring, &ret->type);
        }
        else {
            while(tit->parent != titparent) {/*printf(".")*/;tit++;};
//             printf("\n");
        }
    }
    return tit;
}

static
jsmntok_t *parse_accessors(jsmntok_t *tit, const char *jstring,
                           int *n_ret, Accessor *ret)
{
    PARSE_ARRAY_BODY(parse_accessor, MAX_ACCESSORS);
}

typedef struct {
    int buffer;
    int byteLength;
    int byteOffset;
} BufferView;

static
void print_bufferView(BufferView bv) {
    printf("buffer %d, bufferLength %d, byteOffset %d",
            bv.buffer, bv.byteLength, bv.byteOffset);
}

static
jsmntok_t *parse_bufferView( jsmntok_t *tit, const char *jstring,
                             BufferView *ret )
{
    int n = tit->size;
    int titparent = tit->parent; //remember the parent
    tit++;  //unpack the object

    for(;n--;) {
        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

        if (!strncmp(key, "buffer", len)) {
            ret->buffer = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "byteLength", len)) {
            ret->byteLength = jsontoi(*tit, jstring);
            tit++;
        }
        else if (!strncmp(key, "byteOffset", len)) {
            ret->byteOffset = jsontoi(*tit, jstring);
            tit++;
        }
        else {
            while(tit->parent != titparent) {/*printf(".")*/;tit++;};
            /// fuck make sure we return from within the object
        }
    }
    return tit;
}

jsmntok_t *parse_bufferViews( jsmntok_t *tit, const char *jstring,
                              int *n_ret, BufferView *ret )
{
    PARSE_ARRAY_BODY(parse_bufferView, MAX_BUFFERVIEWS);
}

typedef struct { int byteLength; } Buffer;

static
jsmntok_t *parse_buffer( jsmntok_t *tit, const char *jstring,
                         Buffer *ret )
{
    tit++; // unpack object
    tit++; // skip key. we assume validity and parse directly just the value of 1st key
    ret->byteLength = jsontoi(*tit, jstring);
    tit++;
    return tit;
}

static
jsmntok_t *parse_buffers( jsmntok_t *tit, const char *jstring,
                          int *n_ret, Buffer *ret )
{
    PARSE_ARRAY_BODY(parse_buffer, MAX_BUFFERS)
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

static
void parse_gltf( jsmntok_t *tit, const char *jstring,
                 Gltf *gltf )
{
//     printf("parse_gltf, ");
    int n = tit->size;
//     printf("there are %d gltf tokens\n", n);
    tit++;  //unpack the object

    for(;n--;)  {
//         printf("n %d ", n);
//         printok(*tit, jstring);
        const char *key = &jstring[tit->start];
        size_t len = tit->end - tit->start;
        tit++;

        if      (!strncmp(key, "meshes", len)) {
            tit = parse_meshes(tit, jstring, &(gltf->n_meshes), gltf->meshes);
        }
        else if (!strncmp(key, "buffers", len)) {
            tit = parse_buffers(tit, jstring, &(gltf->n_buffers), gltf->buffers);
        }
        else if (!strncmp(key, "bufferViews", len)) {
            tit = parse_bufferViews(tit, jstring, &(gltf->n_bufferViews), gltf->bufferViews);
        }
        else if (!strncmp(key, "accessors", len)) {
            tit = parse_accessors(tit, jstring, &(gltf->n_accessors), gltf->accessors);
        }
        else {
            /// fuck is that right?
            /// fast forward to next key, recognized by being direct child of 0th token
            while(tit->parent != 0) { /*printf(".");*/ tit++;
            };
//             printf("\n");
        }
    }
}

void show_chunck(Gltf gltf, char *dat) {
    printf("\nread_chunk\n");

    for (int mi=0; mi<1; ++mi) {
        printf("mesh # %d \n", mi);
        Mesh m = gltf.meshes[mi];
        for (int pit=0; pit<1; ++pit) {
            print_primitive(m.primitives[pit]);
        }
    }

    for (int ai=0; ai<gltf.n_accessors; ai++) {
        Accessor acc = gltf.accessors[ai];

        int bvi = acc.bufferView;
        BufferView bv = gltf.bufferViews[bvi];

        /// why don't we need it?
        //         int bi = bv.buffer;
        //         Buffer buffer = gltf.buffers[bi];

        printf("\n ai %d: ", ai);

        print_accessor(acc);
        printf("\n");

        printf("\t");print_bufferView(bv);
        printf("\n");
        int boff = bv.byteOffset;
        printf("byteOffset %d \n", boff);
        if (acc.componentType == 5126) { // float
            float *poo = (float *) &( dat[boff]);
            for (int i=0; i< acc.count; i++) {
                printf(" ( ");
                for (int j=0; j< acc.type; j++){
                    printf("% 2.3f ", *poo++);
                }
                printf(") \n");
            }
            printf("\n");

        }
        else if(acc.componentType == 5123) {

            _type5123 *poo = (_type5123 *) &( dat[boff]);
            for (int i=0; i< acc.count; i++, poo++) {
                printf(" %hu ", *poo);
            }
            printf("\n");
        }
        else err_exit("lksjflksjfsflsdfl");
    }
}

void get_ptr(const Gltf *g, char *dat, int accessor_idx, int *n, char **ptr)
{
    Accessor  acc = g->accessors[accessor_idx];
    BufferView bv = g->bufferViews[acc.bufferView];
    *n = acc.count;
    *ptr = dat + bv.byteOffset; // fuck?
}

// https://www.khronos.org/registry/glTF/specs/2.0/glTF-2.0.html

typedef struct Chunk_Header {
    uint32_t chunkLength;
    uint32_t chunkType;
} Chunk_Header;

typedef struct Gltf_Header {
    // header
    uint32_t magic;
    uint32_t version;
    uint32_t length;
    Chunk_Header jhdr;
} Gltf_Header;

void load_model( const char *fn,
                 int *n_vertices, char **vertices, char **normal, char **uvs,
                 int *n_vertex_idxs, char **vertex_idxs,
                 char **dat ) 
{
    char *raw; size_t rawsize;
    read_file(fn, &rawsize, &raw);
    char *p = raw;

    Gltf_Header header;
    memcpy(&header, p, sizeof(header));
    p += sizeof(header);

    char *jstring = p; // the json chunk of the header
    p+=header.jhdr.chunkLength;

    Chunk_Header bin_header;
    memcpy(&bin_header, raw, sizeof(bin_header));

    uint32_t json_sze  = header.jhdr.chunkLength;
    *dat = jstring + json_sze + sizeof(bin_header);

    jsmn_parser parser;
    int N = 500;
    jsmntok_t tokens[N]; /* fuck?! We expect no more than N JSON tokens */
    jsmn_init(&parser);

    exit_if( jsmn_parse(&parser, jstring, json_sze, tokens, N) < 0 );

    jsmntok_t *tit = tokens;
    jsmn_init(&parser);

    Gltf gltf;

    parse_gltf(tit, jstring, &gltf);

//     show_chunck(gltf, *dat);

    Mesh m = gltf.meshes[0];

    //// temp variables for retrieving data access info
//     int ai; Accessor acc; BufferView bv;

    //// vertex indices
//     ai = m.primitives[0].indices;
//     acc = gltf.accessors[ai];
//     bv = gltf.bufferViews[acc.bufferView];

//     *n_vertex_idxs = acc.count;
//     *vertex_idxs   = *dat + bv.byteOffset;

    get_ptr(&gltf, *dat, m.primitives[0].indices,
            n_vertex_idxs, vertex_idxs);

    //// vertex buffer
//     ai = m.primitives[0].attributes.POSITION;
//     acc = gltf.accessors[ai];
//     bv = gltf.bufferViews[acc.bufferView];

    get_ptr(&gltf, *dat, m.primitives[0].attributes.POSITION,
            n_vertices, vertices);

    get_ptr(&gltf, *dat, m.primitives[0].attributes.NORMAL,
            n_vertices, normal);

    get_ptr(&gltf, *dat, m.primitives[0].attributes.TEXCOORD_n,
            n_vertices, uvs);

    dbg("loaded model. %s with %u vertices\n", fn, *n_vertices);
}


/*

int main(void) {
    char *raw; size_t rawsize;
    read_file("models/a.glb", &rawsize, &raw);

    //     uint32_t *header = (uint32_t *) raw;
    //     uint32_t version = header[1];
    //     uint32_t len     = header[2];
    //     printf("%u %u %lu\n", version, len,rawsize);

    uint32_t *json_header = ((uint32_t *) raw) +3;
    uint32_t json_sze  = json_header[0];
    uint32_t json_type = json_header[1];

    printf("json_sze %u, json type %.*s \n\n", json_sze, 4, (char *) &json_type);

    char *jstring = raw + (5*sizeof(uint32_t)); // 3 ints header + 2 ints json header
    printf("%.*s", json_sze, jstring);

    /// fuck we generally have more than one chunk
    uint32_t *bin_header = (uint32_t *) (jstring + json_sze);
    uint32_t bin_sze  = bin_header[0];
    uint32_t bin_type = bin_header[1];
    char *dat = 2*sizeof(uint32_t) + jstring + json_sze ; /// 2 uints chunk header after json part 
    printf("bin_sze %u, bin type %.*s \n\n", bin_sze, 4, (char *) &bin_type);

    jsmn_parser p;
    int N = 500;
    jsmntok_t tokens[N]; // We expect no more than N JSON tokens 

    jsmn_init(&p);

    int n_tokens = jsmn_parse(&p, jstring, json_sze, tokens, N); // "s" is the char array holding the json c
    dbg(" n_tokens %d\n", n_tokens);

    jsmntok_t *tit = tokens;

    Gltf gltf; /// fuck this is return val

    parse_gltf(tit, jstring, &gltf);

    show_chunck(gltf, dat);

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

*/
