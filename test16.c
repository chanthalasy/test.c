#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int id; char name[128], gender[16]; int korean, english, math, total; } Student;
typedef long long Count;
int compareName(const char *a, const char *b, Count *c) { ++*c; return strcmp(a,b); }
int loadCSV(const char *path, Student **out) {
    FILE *fp = fopen(path,"r");
    if (!fp) { perror(path); exit(1); }
    int n=0, cap=1024; char line[1024];
    Student *a=malloc(cap*sizeof *a);
    if (!a) exit(1);
    if (!fgets(line,sizeof line,fp)) exit(1);
    while (fgets(line,sizeof line,fp)) {
        Student s;
        if (sscanf(line,"%d,%127[^,],%15[^,],%d,%d,%d", &s.id,s.name,s.gender,&s.korean,&s.english,&s.math)!=6) { fprintf(stderr,"Invalid CSV row %d\n",n+2); exit(1); }
        s.total=s.korean+s.english+s.math;
        if(n==cap) { cap*=2; Student *p=realloc(a,cap*sizeof *a); if(!p) exit(1); a=p; }
        a[n++]=s;
    }
    fclose(fp); *out=a; return n;
}
void printStudent(Student s) {
    printf("ID: %d | Name: %s | Korean: %d | English: %d | Math: %d | Total: %d\n",s.id,s.name,s.korean,s.english,s.math,s.total);
}
void swap(Student *a, Student *b) { Student t=*a; *a=*b; *b=t; }
/* Three-way quicksort: handles duplicate names efficiently. */
void quickSort(Student *a,int lo,int hi,Count *c) {
    if(lo>=hi) return;
    char pivot[128]; strcpy(pivot,a[lo+(hi-lo)/2].name);
    int lt=lo,i=lo,gt=hi;
    while(i<=gt) {
        int r=compareName(a[i].name,pivot,c);
        if(r<0) swap(&a[lt++],&a[i++]);
        else if(r>0) swap(&a[i],&a[gt--]);
        else i++;
    }
    quickSort(a,lo,lt-1,c); quickSort(a,gt+1,hi,c);
}
int sequentialSearch(Student *a,int n,const char *name,Count *c,int show,int *ids) {
    int found=0;
    for(int i=0;i<n;i++) if(compareName(a[i].name,name,c)==0) { ids[found++]=a[i].id; if(show) printStudent(a[i]); }
    return found;
}
int binarySearch(Student *a,int n,const char *name,Count *c,int show,int *ids) {
    int lo=0,hi=n-1,mid=-1;
    while(lo<=hi) {
        int m=lo+(hi-lo)/2, r=compareName(a[m].name,name,c);
        if(r==0) { mid=m; break; }
        if(r<0) lo=m+1; else hi=m-1;
    }
    if(mid<0) return 0;
    int left=mid,right=mid;
    while(left>0 && compareName(a[left-1].name,name,c)==0) left--;
    while(right+1<n && compareName(a[right+1].name,name,c)==0) right++;
    int found=0;
    for(int i=left;i<=right;i++) { ids[found++]=a[i].id; if(show) printStudent(a[i]); }
    return found;
}
int cmpID(const void *a,const void *b) { int x=*(const int*)a,y=*(const int*)b; return (x>y)-(x<y); }
void verify(int *a,int na,int *b,int nb) {
    if(na!=nb) { fprintf(stderr,"Search mismatch\n"); exit(1); }
    qsort(a,na,sizeof *a,cmpID); qsort(b,nb,sizeof *b,cmpID);
    if(memcmp(a,b,na*sizeof *a)!=0) { fprintf(stderr,"Search mismatch\n"); exit(1); }
}
void runExperiment(Student *a,Student *b,int n,Count sort,int *x,int *y) {
    int checkpoints[]={1,5,10,20,50,100,200,500,1000};
    int p=0, first=0; Count seq=0,bin=0;
    printf("\nComparison Results\n%6s %16s %16s\n","K","Sequential","Quick + Binary");
    for(int k=1;k<=1000;k++) {
        const char *name=(k%5==0)?"__NOT_FOUND__":a[((long long)(k-1)*7919)%n].name;
        int na=sequentialSearch(a,n,name,&seq,0,x), nb=binarySearch(b,n,name,&bin,0,y);
        verify(x,na,y,nb);
        if(!first && sort+bin<seq) first=k;
        if(k==checkpoints[p]) { printf("%6d %16lld %16lld\n",k,seq,sort+bin); p++; }
    }
    printf("First crossover K: %d\n",first);
}
int main(int argc,char **argv) {
    Student *a; int n=loadCSV(argc>1?argv[1]:"dataset_id_ascending (1).csv",&a);
    if(n==0) { free(a); return 1; }
    Student *b=malloc(n*sizeof *b); int *x=malloc(n*sizeof *x),*y=malloc(n*sizeof *y);
    if(!b||!x||!y) return 1;
    memcpy(b,a,n*sizeof *b); Count sort=0,s=0,t=0;
    quickSort(b,0,n-1,&sort);
    const char *name=argc>2?argv[2]:a[0].name;
    printf("Students: %d\nQuick Sort comparisons: %lld\nSearch Result: %s\n",n,sort,name);
    int na=sequentialSearch(a,n,name,&s,1,x),nb=binarySearch(b,n,name,&t,0,y);
    verify(x,na,y,nb); if(!na) puts("Not found");
    printf("Matches: %d (both methods verified)\n",na);
    runExperiment(a,b,n,sort,x,y);
    free(a); free(b); free(x); free(y); return 0;
}
