#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#define N 100
#define K 1000000
#define CAP 202
typedef struct { int id; char name[80], gender; int kor, eng, math; } Student;
typedef struct { int m,s,method,slots[CAP],density[101],collisions,maxprobe; } Table;
static Student a[N], sorted[N];
static volatile int target, sink;
static int hash(int id,int m,int method){
 if(method==0) return id%m;
 if(method==1){ unsigned long long square=(unsigned long long)id*id; char buf[32]; snprintf(buf,sizeof buf,"%llu",square); int len=(int)strlen(buf), start=(len-3)/2, v=0; if(start<0)start=0; for(int i=start;i<len && i<start+3;i++)v=v*10+buf[i]-'0'; return v%m; }
 int sum=0; do{sum+=id%1000;id/=1000;}while(id); return sum%m;
}
static void build(Table *t,int m,int s,int method){ memset(t,0,sizeof *t);t->m=m;t->s=s;t->method=method;int cap=m*s;for(int i=0;i<cap;i++)t->slots[i]=-1;for(int i=0;i<N;i++){int h=hash(a[i].id,m,method);t->density[h]++;int p=0;for(;p<cap;p++){int j=(h*s+p)%cap;if(t->slots[j]==-1){t->slots[j]=i;break;}t->collisions++;}if(p==cap){fprintf(stderr,"Table full\n");exit(1);}if(p+1>t->maxprobe)t->maxprobe=p+1;}}
static int hsearch(const Table*t,int id){int cap=t->m*t->s,h=hash(id,t->m,t->method);for(int p=0;p<cap;p++){int i=t->slots[(h*t->s+p)%cap];if(i<0)return -1;if(a[i].id==id)return i;}return -1;}
static int cmp(const void*x,const void*y){int u=((const Student*)x)->id,v=((const Student*)y)->id;return (u>v)-(u<v);}
static int bsearch_id(int id){int l=0,r=N-1;while(l<=r){int mid=l+(r-l)/2;if(sorted[mid].id==id)return mid;if(sorted[mid].id<id)l=mid+1;else r=mid-1;}return -1;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
int main(int argc,char**argv){const char*path=argc>1?argv[1]:"dataset_id_ascending(100 sampled).csv";FILE*f=fopen(path,"r");if(!f){perror(path);return 1;}char line[512];if(!fgets(line,sizeof line,f)){fclose(f);return 1;}int n=0;while(fgets(line,sizeof line,f)){if(n>=N||sscanf(line,"%d,%79[^,],%c,%d,%d,%d",&a[n].id,a[n].name,&a[n].gender,&a[n].kor,&a[n].eng,&a[n].math)!=6){fprintf(stderr,"Invalid CSV row\n");fclose(f);return 1;}n++;}fclose(f);if(n!=N){fprintf(stderr,"Expected 100 rows\n");return 1;}Table t[3],non;build(&t[0],101,2,0);build(&non,100,2,0);build(&t[1],101,2,1);build(&t[2],101,2,2);printf("[Experiment 1] Prime vs Non-Prime\nm     s     Capacity     Collisions\n101   2     202          %d\n100   2     200          %d\n",t[0].collisions,non.collisions);const char*names[]={"Division","Mid-Square","Folding"};printf("\n[Experiment 2] Hash Functions\nMethod       Collisions    Max Probe Length\n");for(int j=0;j<3;j++)printf("%-12s %10d %19d\n",names[j],t[j].collisions,t[j].maxprobe);printf("\nBucket   Division   Mid-Square   Folding\n");for(int i=0;i<101;i++)printf("%3d %10d %12d %9d\n",i,t[0].density[i],t[1].density[i],t[2].density[i]);for(int j=0;j<3;j++){int used=0,max=0;for(int i=0;i<101;i++){int d=t[j].density[i];used+=d>0;if(d>max)max=d;}printf("%s: used=%d empty=%d max density=%d\n",names[j],used,101-used,max);for(int i=0;i<N;i++)if(hsearch(&t[j],a[i].id)!=i)return 2;}memcpy(sorted,a,sizeof a);qsort(sorted,N,sizeof(Student),cmp);srand(42);target=a[rand()%N].id;int idx=hsearch(&t[0],target);Student x=a[idx];printf("\n[Experiment 3] Search Performance\nID: %d Name: %s Korean: %d English: %d Math: %d Total: %d\nSearches: %d\n",x.id,x.name,x.kor,x.eng,x.math,x.kor+x.eng+x.math,K);double start=now();for(int i=0;i<K;i++)sink=hsearch(&t[0],target);double h=now()-start;start=now();for(int i=0;i<K;i++)sink=bsearch_id(target);double b=now()-start;printf("Method           Total Time (ms)    Average Time (ns)\nHash Search      %15.6f %20.3f\nBinary Search    %15.6f %20.3f\n",h*1e3,h*1e9/K,b*1e3,b*1e9/K);return 0;}
