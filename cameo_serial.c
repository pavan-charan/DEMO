#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

static double now_sec(void) {
    return (double)clock() / CLOCKS_PER_SEC;
}

/* simple synthetic series */
void gen_series(double *x, int n) {
    for (int i = 0; i < n; ++i)
        x[i] = sin(2.0*M_PI*i/100.0) + 0.5*sin(2.0*M_PI*i/500.0);
}

double mean(const double *x, int n) {
    double s = 0.0;
    for (int i = 0; i < n; ++i) s += x[i];
    return s / n;
}

double *acf_compute(const double *x, int n, int maxlag) {
    double *r = malloc((maxlag+1) * sizeof(double));
    double mu = mean(x,n);
    double var=0.0;
    for (int i=0;i<n;i++){ double d=x[i]-mu; var+=d*d; }
    if (var<=0){ for(int k=0;k<=maxlag;k++) r[k]=0; return r; }

    for (int k=0;k<=maxlag;k++) {
        double cov=0.0;
        for (int i=0;i<n-k;i++) cov += (x[i]-mu)*(x[i+k]-mu);
        r[k]=cov/var;
    }
    return r;
}

void reconstruct(const double *orig,int n,const int *kept,int m,double *out){
    for (int i=0;i<n;i++) out[i]=0;
    for (int j=0;j<m-1;j++){
        int a=kept[j], b=kept[j+1];
        double v0=orig[a], v1=orig[b];
        int span=b-a; if(span<=0) continue;
        for (int t=0;t<=span;t++){
            double alpha=(double)t/span;
            out[a+t]=(1-alpha)*v0+alpha*v1;
        }
    }
}

int largest_segment(const int *kept,int m){
    int maxlen=-1,maxj=0;
    for (int j=0;j<m-1;j++){
        int len=kept[j+1]-kept[j];
        if(len>maxlen){maxlen=len;maxj=j;}
    }
    return maxj;
}

void insert_at(int *kept,int *m_ptr,int pos,int val){
    int m=*m_ptr;
    for (int i=m;i>pos;i--) kept[i]=kept[i-1];
    kept[pos]=val; *m_ptr=m+1;
}

int cameo_simple(const double *x,int n,int maxlag,double eps,int *kept,int max_points){
    kept[0]=0; kept[1]=n-1; int m=2;
    double *recon=malloc(n*sizeof(double));
    double *acf_orig=acf_compute(x,n,maxlag);

    for(;;){
        reconstruct(x,n,kept,m,recon);
        double *acf_recon=acf_compute(recon,n,maxlag);
        double maxdev=0;
        for(int k=1;k<=maxlag;k++){
            double dev=fabs(acf_orig[k]-acf_recon[k]);
            if(dev>maxdev) maxdev=dev;
        }
        free(acf_recon);

        if(maxdev<=eps || m>=max_points){ free(acf_orig); free(recon); return m; }

        int j=largest_segment(kept,m);
        int a=kept[j], b=kept[j+1];
        int mid=(a+b)/2;
        if(mid==a||mid==b){ free(acf_orig); free(recon); return m; }
        insert_at(kept,&m,j+1,mid);
    }
}

int main(int argc,char*argv[]){
    if(argc!=4){ fprintf(stderr,"Usage: %s N MAXLAG EPS\n",argv[0]); return 1;}
    int n=atoi(argv[1]), maxlag=atoi(argv[2]); double eps=atof(argv[3]);
    double *x=malloc(n*sizeof(double)); gen_series(x,n);
    int *kept=malloc(n*sizeof(int));

    double t0=now_sec();
    int m=cameo_simple(x,n,maxlag,eps,kept,n);
    double t1=now_sec();

    size_t orig_bytes=(size_t)n*sizeof(double);
    size_t payload=(size_t)m*(sizeof(int)+sizeof(double));
    double cr=(double)orig_bytes/payload;

    printf("N=%d kept=%d CR=%.3f time=%.4f sec\n",n,m,cr,t1-t0);
    free(x); free(kept); return 0;
}
