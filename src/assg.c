#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assg.h"

//makes a node on the heap (malloc heap not the min heap lol)
Node *create_node(int x, int y, int g, int h, Node *parent) {
    Node *n = malloc(sizeof(Node));
    if (n == NULL) {
        printf("malloc died\n");
        exit(1);
    }

    n->x = x;
    n->y = y;
    n->g = g;
    n->h = h;
    n->f = g + h;   // f = g + h
    n->parent = parent;
    return n;
}

// does a come out before b??   order is  f , then h, then x ,then y
static bool comes1st(const Node *a,const Node *b){
    if(a->f!=b->f) return a->f < b->f;
    if(a->h != b->h) return a->h<b->h;
    if(a->x!=b->x)  return a->x < b->x;
    return a->y<b->y;
}

static void swapp(MinHeap *heap,int i,int j){
  Node *tmp=heap->data[i];
  heap->data[i]=heap->data[j];
  heap->data[j]=tmp;
}


/*0PEN LIST (min heap) ------*/

void heap_init(MinHeap *heap)
{
    heap->size = 0;
    heap->capacity = 16;  //starts small, doubles later
    heap->data = malloc(sizeof(Node*) * heap->capacity);
    if (!heap->data)
    {
        printf("malloc died\n");
        exit(1);
    }
}

/* goes UP. keep swaping with the parent till parent is smaller */
void heapify_up(MinHeap *heap, int index)
{
    for (int i = index; i > 0; i = (i - 1) / 2) {
        int par = (i - 1) / 2;
        if (!comes1st(heap->data[i], heap->data[par]))
            break;   /* already fine */
        swapp(heap, i, par);
    }
}

/*
 * The following function has code approach from Anthropic Claude
 * Prompted by Manjot on 2026-12-03
 */
// goes DOWN, swap with the smaller kid
void heapify_down(MinHeap *heap, int index){
    int i=index;
    while(1)
    {
        int l=2*i+1, r=2*i+2;
        int sm=i;     //smallest one out of me + 2 kids
        if(l<heap->size && comes1st(heap->data[l],heap->data[sm])) sm=l;
        if(r < heap->size && comes1st(heap->data[r], heap->data[sm]))  sm=r;
        if(sm==i) break;   //no kid is smaller so done
        swapp(heap,i,sm);
        i=sm;
    }
}

void heap_insert(MinHeap *heap, Node *node){
    if(heap->size==heap->capacity){
        //full, double it
        heap->capacity*=2;
        Node **nw=realloc(heap->data,sizeof(Node*)*heap->capacity);
        if(nw==NULL){ printf("realloc died\n"); exit(1); }
        heap->data=nw;
    }
    heap->data[heap->size]=node;   // put at the end then bubble up
    heap->size++;
    heapify_up(heap,heap->size-1);
}

/* top is always the min. take it, put LAST one on top, push it down */
Node *heap_extract_min(MinHeap *heap) {
  if (heap->size == 0)
    return NULL;

  Node *top = heap->data[0];
  heap->data[0] = heap->data[--heap->size];
  heapify_down(heap, 0);
  return top;
}

// just a normal loop, heap isnt sorted by x y so cant do better.  -1 = not there
int heap_find(const MinHeap *heap, int x, int y){
    for(int i=0;i<heap->size;i++){
        if(heap->data[i]->x==x && heap->data[i]->y==y) return i;
    }
    return -1;
}

/*
 * The following function has code approach from Anthropic Claude
 * Prompted by Manjot on 2026-12-03
 */
void heap_decrease_key(MinHeap *heap, int index, int new_g, int new_h){
    Node *n=heap->data[index];
    n->g=new_g;
    n->h=new_h;
    n->f=new_g+new_h;
    heapify_up(heap,index);    //got smaller so it goes up
    heapify_down(heap,index);  // only does smth if new g was actualy bigger, just incase
}

bool heap_is_empty(const MinHeap *heap){ return heap->size==0; }

//frees the nodes still in here AND the array
void heap_free(MinHeap *heap)
{
    for(int i=0;i<heap->size;i++) free(heap->data[i]);
    free(heap->data);
    heap->data=NULL;
    heap->size=0; heap->capacity=0;
}


/*CLOSED LIST  same thing but no order, just an array */

void closed_list_init(ClosedList *list){
    list->size=0;
    list->capacity=16;
    list->data = malloc(sizeof(Node*)*list->capacity);
    if(list->data==NULL){ printf("malloc died\n"); exit(1); }
}

void closed_list_add(ClosedList *list, Node *node) {
  if (list->size == list->capacity) {
    list->capacity *= 2;
    Node **bigger = realloc(list->data, sizeof(Node*) * list->capacity);
    if (!bigger) {
      printf("realloc died\n");
      exit(1);
    }
    list->data = bigger;
  }
  list->data[list->size] = node;
  list->size++;
}


bool closed_list_contains(const ClosedList *list, int x, int y)
{
    int i = 0;
    while (i < list->size)
    {
        const Node *n = list->data[i];
        if (n->x == x && n->y == y)
            return true;
        i++;
    }
    return false;
}

void closed_list_free(ClosedList *list){
    for(int i=0;i<list->size;i++)  free(list->data[i]);
    free(list->data);
    list->data=NULL;
    list->size=0;  list->capacity=0;
}


/* ----- actual A* stuff ------ */

typedef struct{ int x,y,w,h; } Wal;

//what each square on the grid is rn
#define NOTHING 0
#define WALL 1
#define INOPEN 2
#define INCLOSED 3

// manhattan distance
static int manh(int x1,int y1,int x2,int y2){
    return abs(x1-x2)+abs(y1-y2);
}

/*
 * The following function has code approach from Anthropic Claude
 * Prompted by Manjot on 2026-12-04
 */
//parents go end -> start so fill the array backwards then print
static void printpath(Node *last)
{
    int cnt=0;
    for(Node *p=last;p!=NULL;p=p->parent) cnt++;
    Node **arr=malloc(sizeof(Node*)*cnt);
    if(arr==NULL){ printf("malloc died\n"); exit(1); }
    int i=cnt-1;
    for(Node *p=last; p!=NULL; p=p->parent) arr[i--]=p;

    printf("Path:\n");
    for(i=0;i<cnt;i++){
        if(i>0) printf(" ");    // space BETWEEN only, none at the end
        printf("(%d, %d)",arr[i]->x,arr[i]->y);
    }
    free(arr);
}

/*
 * The following function has code approach from Anthropic Claude
 * Prompted by Manjot on 2026-12-04
 */
int main(void)
{
    int sx,sy,ex,ey;   //start and end

    // have to print the input back too, expected output files have it
    printf("Start:\n");
    if(scanf(" ( %d , %d )",&sx,&sy)!=2) return 1;
    printf("(%d, %d)\n",sx,sy);
    printf("End:\n");
    if(scanf(" ( %d , %d )",&ex,&ey)!=2) return 1;
    printf("(%d, %d)\n",ex,ey);

    //smallest box w everything in it. long long bc numbers can be near int max and x+w would overflow
    long long mnx= sx<ex?sx:ex,  mxx= sx>ex?sx:ex;
    long long mny= sy<ey?sy:ey, mxy= sy>ey?sy:ey;

    printf("Walls:\n");
    int wcnt=0,wcap=8;
    Wal *wals=malloc(sizeof(Wal)*wcap);
    if(wals==NULL) return 1;
    Wal t;
    // "done" doesnt start with ( so scanf fails and loop stops
    while(scanf(" ( %d , %d ) , %d , %d",&t.x,&t.y,&t.w,&t.h)==4)
    {
        printf("(%d, %d), %d, %d\n",t.x,t.y,t.w,t.h);
        if(wcnt==wcap){
            wcap*=2;
            Wal *nw=realloc(wals,sizeof(Wal)*wcap);
            if(nw==NULL){ free(wals); return 1; }
            wals=nw;
        }
        wals[wcnt++]=t;
        long long rx=(long long)t.x+t.w-1 , ty=(long long)t.y+t.h-1;  //north east corner of the wall
        if(t.x<mnx) mnx=t.x;
        if(t.y<mny) mny=t.y;
        if(rx>mxx) mxx=rx;
        if(ty>mxy)  mxy=ty;
    }
    printf("done\n");

    long long W=mxx-mnx+1, H=mxy-mny+1;
    printf("SW Corner:\n(%lld, %lld), %lld, %lld\n",mnx,mny,W,H);

    /* grid is 1 long array,  square (x,y) is at (y-mny)*W + (x-mnx)
      using this to check closed/wall instead of looping the whole closed list every time, way faster */
    char *grd=calloc((size_t)(W*H),1);
    if(grd==NULL){ free(wals); return 1; }
    for(int i=0;i<wcnt;i++){
        for(int j=0;j<wals[i].h;j++)
            memset(grd + (wals[i].y-mny+j)*W + (wals[i].x-mnx), WALL, wals[i].w);  //1 row of the wall
    }
    free(wals);  //dont need anymore

    MinHeap op;   ClosedList cl;
    heap_init(&op);
    closed_list_init(&cl);

    printf("Start Search:\n");
    heap_insert(&op, create_node(sx,sy,0,manh(sx,sy,ex,ey),NULL));
    grd[(sy-mny)*W+(sx-mnx)]=INOPEN;

    int dx[4]={-1,1,0,0};   // left right top bottom
    int dy[4]={0,0,1,-1};

    while(!heap_is_empty(&op))
    {
        Node *c=heap_extract_min(&op);   //best one
        closed_list_add(&cl,c);
        grd[(c->y-mny)*W+(c->x-mnx)]=INCLOSED;
        printf("(%d, %d)\n",c->x,c->y);

        if(c->x==ex && c->y==ey){   //reached
            printf("G\n");
            printpath(c);
            break;
        }

        for(int i=0;i<4;i++){
            long long nx=(long long)c->x+dx[i], ny=(long long)c->y+dy[i];
            if(nx<mnx||nx>mxx || ny<mny||ny>mxy) continue;  // out of the grid
            char *sq=&grd[(ny-mny)*W+(nx-mnx)];
            if(*sq==WALL || *sq==INCLOSED) continue;

            int ng=c->g+1;   //every step costs 1
            if(*sq==NOTHING){
                //never seen before
                heap_insert(&op, create_node((int)nx,(int)ny,ng,manh((int)nx,(int)ny,ex,ey),c));
                *sq=INOPEN;
            }
            else{
                // already in open, see if this way is shorter
                int id=heap_find(&op,(int)nx,(int)ny);
                if(id!=-1 && ng<op.data[id]->g){
                    op.data[id]->parent=c;   //parent first bc index moves after decrease key
                    heap_decrease_key(&op,id,ng,op.data[id]->h);
                }
            }
        }

        // check AFTER adding neighbours. nothing left = F comes instead of P
        if(heap_is_empty(&op)) printf("F");
        else printf("P\n");
    }

    //every node is in exactly one of these 2 so this frees everything
    heap_free(&op);
    closed_list_free(&cl);
    free(grd);
    return 0;
}
