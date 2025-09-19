#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <omp.h>

static double now_sec(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

/* simple synthetic series */
void gen_series(double *x, int n) {
    for (int i = 0; i < n; ++i)
        x[i] = sin(2.0*M_PI*i/100.0) + 0.5*sin(2.0*M_PI*i/500.0);
}

/* mean */
double mean(const double *x, int n) {
    double s = 0.0;
    for (int i = 0; i < n; ++i) s += x[i];
    return s / n;
}

/* compute autocorrelation r[0..maxlag] (parallel over lags) */
double *acf_compute(const double *x, int n, int maxlag, int num_threads) {
    double *r = malloc((maxlag+1) * sizeof(double));
    if (!r) return NULL;
    double mu = mean(x, n);

    double var = 0.0;
    #pragma omp parallel for reduction(+:var) num_threads(num_threads)
    for (int i = 0; i < n; ++i) {
        double d = x[i] - mu;
        var += d * d;
    }

    if (var <= 0.0) {
        for (int k = 0; k <= maxlag; ++k) r[k] = 0.0;
        return r;
    }

    #pragma omp parallel for num_threads(num_threads)
    for (int k = 0; k <= maxlag; ++k) {
        double cov = 0.0;
        int lim = n - k;
        for (int i = 0; i < lim; ++i) cov += (x[i] - mu) * (x[i+k] - mu);
        r[k] = cov / var;
    }
    return r;
}

/* reconstruct linear interpolation between kept indices */
void reconstruct(const double *orig, int n, const int *kept, int m, double *out) {
    /* fill with zeros just in case */
    for (int i = 0; i < n; ++i) out[i] = 0.0;

    for (int j = 0; j < m-1; ++j) {
        int a = kept[j], b = kept[j+1];
        double v0 = orig[a], v1 = orig[b];
        int span = b - a;
        if (span <= 0) continue;
        for (int t = 0; t <= span; ++t) {
            double alpha = (double)t / span;
            out[a + t] = (1.0 - alpha) * v0 + alpha * v1;
        }
    }
}

/* return index of largest segment among kept[0..m-1] */
int largest_segment(const int *kept, int m) {
    int maxlen = -1, maxj = 0;
    for (int j = 0; j < m-1; ++j) {
        int len = kept[j+1] - kept[j];
        if (len > maxlen) { maxlen = len; maxj = j; }
    }
    return maxj;
}

/* insert value val at kept[pos] (assumes space) */
void insert_at(int *kept, int *m_ptr, int pos, int val) {
    int m = *m_ptr;
    for (int i = m; i > pos; --i) kept[i] = kept[i-1];
    kept[pos] = val;
    *m_ptr = m + 1;
}

/* Simplified CAMEO-like routine: split largest segment until ACF constraint satisfied */
int cameo_simple(const double *x, int n, int maxlag, double eps, int *kept, int max_points, int num_threads) {
    omp_set_num_threads(num_threads);
    kept[0] = 0; kept[1] = n-1; int m = 2;
    double *recon = malloc(n * sizeof(double));
    if (!recon) return -1;
    double *acf_orig = acf_compute(x, n, maxlag, num_threads);
    if (!acf_orig) { free(recon); return -1; }

    for (int iter = 0; ; ++iter) {
        reconstruct(x, n, kept, m, recon);
        double *acf_recon = acf_compute(recon, n, maxlag, num_threads);
        if (!acf_recon) { free(acf_orig); free(recon); return -1; }

        double maxdev = 0.0;
        for (int k = 1; k <= maxlag; ++k) {
            double dev = fabs(acf_orig[k] - acf_recon[k]);
            if (dev > maxdev) maxdev = dev;
        }
        free(acf_recon);

        if (maxdev <= eps) { free(acf_orig); free(recon); return m; }
        if (m >= max_points) { free(acf_orig); free(recon); return m; }

        int j = largest_segment(kept, m);
        int a = kept[j], b = kept[j+1];
        int mid = (a + b) / 2;
        if (mid == a || mid == b) { free(acf_orig); free(recon); return m; }
        insert_at(kept, &m, j+1, mid);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr,"Usage: %s NUM_POINTS MAX_LAG ACF_EPS NUM_THREADS\n", argv[0]);
        fprintf(stderr,"Example: %s 50000 40 0.02 4\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    int maxlag = atoi(argv[2]);
    double eps = atof(argv[3]);
    int threads = atoi(argv[4]);
    if (n < 32 || maxlag < 1 || threads < 1) { fprintf(stderr,"Bad args\n"); return 2; }

    omp_set_num_threads(threads);
    double t0 = now_sec();
    double *x = malloc(n * sizeof(double));
    if (!x) { perror("malloc"); return 3; }
    gen_series(x, n);

    int *kept = malloc(n * sizeof(int));
    if (!kept) { perror("malloc"); free(x); return 4; }

    int m = cameo_simple(x, n, maxlag, eps, kept, n, threads);
    double t1 = now_sec();

    /* reconstruct and compute crude compression */
    double *recon = malloc(n * sizeof(double));
    if (!recon) { perror("malloc"); free(x); free(kept); return 5; }
    reconstruct(x, n, kept, m, recon);

    size_t orig_bytes = (size_t)n * sizeof(double);
    size_t payload = (size_t)m * (sizeof(int) + sizeof(double));
    double cr = (double)orig_bytes / (double)payload;

    printf("N=%d kept=%d CR=%.3f time=%.4f s\n", n, m, cr, t1 - t0);

    /* optional: print kept indices if small */
    if (m <= 50) {
        printf("Kept indices (%d): ", m);
        for (int i = 0; i < m; ++i) printf("%d ", kept[i]);
        printf("\n");
    }

    free(x); free(kept); free(recon);
    return 0;
}
