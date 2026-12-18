#ifndef MAME_MALLOC_H
# define MAME_MALLOC_H

# include<stdbool.h>
# include<stddef.h>

# define MAME_MALLOC_ENABLE_ASSERTION
# define MAME_MALLOC_ENABLE_PROFILE

# ifdef __cplusplus
extern "C" {
# endif

void mameMalloc_initialize( void* pool, size_t size, int block_width );
void mameMalloc_finalize();
void* mameMalloc_alloc( size_t size );
void mameMalloc_free( void* p );

/* malloc and free are defined on top of the two above unless this is set.
 * Turn them off to keep the global allocator for something else - a test that
 * wants AddressSanitizer, for instance, since ASan replaces malloc as well. */
# ifndef MAME_MALLOC_DISABLE_STD_INTERFACE
void* malloc( size_t size );
void free( void* p );
void* calloc( size_t count, size_t size );
void* realloc( void* p, size_t size );
# endif

typedef enum {
    MAME_MALLOC_UNINITIALIZED = 0,
    MAME_MALLOC_INITIALIZED,
} mameMalloc_state;

typedef struct mameMalloc_header{
    struct mameMalloc_header* next;
    bool is_used;
} mameMalloc_header;

typedef struct {
    mameMalloc_state state;

    mameMalloc_header* pool_head;
    mameMalloc_header* pool_tail;
    int block_width;
} mameMalloc_environment;

static inline int mameMalloc_calcRequiredBlocks( size_t size );
static inline int mameMalloc_getFreeBlocks( mameMalloc_header* header );
static inline void* mameMalloc_calcPtrToNextNode( mameMalloc_header* current_node, int current_blocks );
static inline void mameMalloc_printProfile();

# ifdef MAME_MALLOC_ENABLE_ASSERTION
#  include<assert.h>
#  define MAME_MALLOC_ASSERT( X ) do{ assert( (X) );}while(0)
# else
#  define MAME_MALLOC_ASSERT( X )
# endif

# ifdef MAME_MALLOC_ENABLE_PROFILE
#  include<stdio.h>
static int used_blocks = 0;
#  define MAME_MALLOC_ADD_used_blocks( X )  \
    do { \
        used_blocks += (X); \
    }while(0)
#  define MAME_MALLOC_SUB_used_blocks( X )  \
    do{ \
        used_blocks -= (X); \
    }while(0)
#  define MAME_MALLOC_RESET_used_blocks()  \
    do{ \
        used_blocks = 0; \
    }while(0)
# else
#  define MAME_MALLOC_ADD_used_blocks( X )
#  define MAME_MALLOC_SUB_used_blocks( X )
#  define MAME_MALLOC_RESET_used_blocks()
# endif

static mameMalloc_environment mameMalloc_env[1];

void mameMalloc_initialize( void* pool, size_t pool_size, int block_width )
{
    MAME_MALLOC_ASSERT( mameMalloc_env->state == MAME_MALLOC_UNINITIALIZED );
    MAME_MALLOC_ASSERT( pool != NULL );
    MAME_MALLOC_ASSERT( 0 < pool_size );
    MAME_MALLOC_ASSERT( 0 < block_width );
    /* Headers carry a pointer, so a block has to be wide enough to keep the
     * next one on a boundary that pointer can be read from. */
    MAME_MALLOC_ASSERT( sizeof( mameMalloc_header* ) <= ( (size_t)1 << block_width ) );

    /* The caller's buffer is not aligned for us either, so skip up to the
     * first address a header may be placed at. */
    size_t alignment = sizeof( mameMalloc_header* );
    size_t offset = ( alignment - ( (size_t)pool & ( alignment - 1 ) ) ) & ( alignment - 1 );
    MAME_MALLOC_ASSERT( offset + ( (size_t)1 << block_width ) <= pool_size );

    mameMalloc_env->state = MAME_MALLOC_INITIALIZED;
    mameMalloc_env->block_width = block_width;

    int whole_blocks = ( pool_size - offset ) >> block_width;

    mameMalloc_env->pool_head = (mameMalloc_header*)( (unsigned char*)pool + offset );
    mameMalloc_env->pool_tail = mameMalloc_calcPtrToNextNode( mameMalloc_env->pool_head,  whole_blocks);
    mameMalloc_env->pool_head->next = mameMalloc_env->pool_tail;
    mameMalloc_env->pool_head->is_used = false;
}

void mameMalloc_finalize()
{
    MAME_MALLOC_RESET_used_blocks();

    mameMalloc_env->state = MAME_MALLOC_UNINITIALIZED;

    mameMalloc_env->pool_head = NULL;
    mameMalloc_env->pool_tail = NULL;
    mameMalloc_env->block_width = 0;
}

void* mameMalloc_alloc( size_t required_size )
{
    /* With the std interface on this backs the global malloc, so it is reached
     * before main by library constructors and after mameMalloc_finalize by
     * teardown code. Asserting here cannot work: assert formats its message
     * through malloc and free, so it re-enters until the stack runs out. */
    if( mameMalloc_env->state != MAME_MALLOC_INITIALIZED )
    {
        return NULL;
    }

    MAME_MALLOC_ASSERT( 0 < required_size );

    if( (size_t)mameMalloc_env->pool_tail - (size_t)mameMalloc_env->pool_head < required_size )
    {
        return NULL;
    }

    int required_blocks = mameMalloc_calcRequiredBlocks( required_size );
    MAME_MALLOC_ASSERT( 0 < required_blocks );

    mameMalloc_header* current_node = mameMalloc_env->pool_head;
    while( current_node < mameMalloc_env->pool_tail )
    {
        int current_blocks = mameMalloc_getFreeBlocks( current_node );
        if( required_blocks <= current_blocks )
        {
            mameMalloc_header* new_free_node_header = mameMalloc_calcPtrToNextNode( current_node, required_blocks );
            if( new_free_node_header + 1 <= current_node->next )
            {
                new_free_node_header->next = current_node->next;
                new_free_node_header->is_used = false;
                current_node->next = new_free_node_header;
            }

            MAME_MALLOC_ADD_used_blocks( mameMalloc_getFreeBlocks( current_node ) );

            mameMalloc_header* new_used_node_header = current_node;
            new_used_node_header->is_used = true;
            return new_used_node_header + 1;
        }

        current_node = current_node->next;
    }

    return NULL;
}

void mameMalloc_free( void* p )
{
    if( mameMalloc_env->state != MAME_MALLOC_INITIALIZED )
    {
        return;
    }

    if( p == NULL )
    {
        return;
    }

    mameMalloc_header* request_free_node = ( ( mameMalloc_header* ) p ) - 1;
    request_free_node->is_used = false;

    mameMalloc_header* prev_request_free_node = mameMalloc_env->pool_head;
    while( prev_request_free_node != request_free_node && prev_request_free_node->next != request_free_node )
    {
        prev_request_free_node = prev_request_free_node->next;
    }

    MAME_MALLOC_SUB_used_blocks( mameMalloc_getFreeBlocks( request_free_node ) );

    if( request_free_node->next < mameMalloc_env->pool_tail && !request_free_node->next->is_used )
    {
        request_free_node->next = request_free_node->next->next;
    }

    if( !prev_request_free_node->is_used )
    {
        prev_request_free_node->next = request_free_node->next;
    }
}

static inline int mameMalloc_calcRequiredBlocks( size_t size )
{
    return ( ( size + sizeof( mameMalloc_header ) - 1 ) >> mameMalloc_env->block_width ) + 1;
}

static inline int mameMalloc_getFreeBlocks( mameMalloc_header* header )
{
    if ( header->is_used ) {
        return 0;
    }

    size_t node_size = ( (size_t)header->next - (size_t)header );
    return ( ( node_size - 1 ) >> mameMalloc_env->block_width ) + 1;
}

static inline void* mameMalloc_calcPtrToNextNode( mameMalloc_header* current_node, int current_blocks )
{
    size_t node_size = current_blocks << mameMalloc_env->block_width;
    return (void*)( (size_t)current_node +  node_size );
}

static inline void mameMalloc_printProfile()
{
# ifdef MAME_MALLOC_ENABLE_PROFILE
    size_t whole_memory_size = (size_t)mameMalloc_env->pool_tail - (size_t)mameMalloc_env->pool_head;
    int whole_blocks = whole_memory_size >> mameMalloc_env->block_width;
    printf("Total block usage : %d / %d\n", used_blocks, whole_blocks );
# endif
}

# ifndef MAME_MALLOC_DISABLE_STD_INTERFACE
#  include<string.h>

void* malloc( size_t size )
{
    return mameMalloc_alloc( size );
}

void free( void* p )
{
    mameMalloc_free( p );
}

void* calloc( size_t count, size_t size )
{
    if( count != 0 && ( (size_t)-1 ) / count < size )
    {
        return NULL;
    }

    void* p = mameMalloc_alloc( count * size );
    if( p != NULL )
    {
        memset( p, 0, count * size );
    }

    return p;
}

void* realloc( void* p, size_t size )
{
    if( p == NULL )
    {
        return mameMalloc_alloc( size );
    }

    if( size == 0 )
    {
        mameMalloc_free( p );
        return NULL;
    }

    mameMalloc_header* header = ( ( mameMalloc_header* ) p ) - 1;
    size_t usable_size = (size_t)header->next - (size_t)header - sizeof( mameMalloc_header );
    if( size <= usable_size )
    {
        return p;
    }

    void* moved = mameMalloc_alloc( size );
    if( moved != NULL )
    {
        memcpy( moved, p, usable_size );
        mameMalloc_free( p );
    }

    return moved;
}
# endif

# ifdef __cplusplus
}
# endif

#  undef MAME_MALLOC_ASSERT
#  undef MAME_MALLOC_ADD_used_blocks
#  undef MAME_MALLOC_SUB_used_blocks
#  undef MAME_MALLOC_RESET_used_blocks

# undef MAME_MALLOC_ENABLE_PROFILE
# undef MAME_MALLOC_ENABLE_ASSERTION

#endif // MAME_MALLOC_H
