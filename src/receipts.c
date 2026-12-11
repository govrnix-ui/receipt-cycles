/* Per-decision receipt pipeline microbenchmark (C / OpenSSL libcrypto).
 * Mirrors govrnix-receipts (commit e4c62ad): in-toto Statement -> canonical JSON
 * -> DSSE PAE -> ECDSA P-256/SHA-256 -> envelope -> RFC 9162 Merkle leaf + root
 * -> signed tree head (STH). Each stage is timed with rdtsc.
 * Usage: receipts <n_receipts> <req_bytes> <resp_bytes> <sth_batch> <alg:p256|ed25519> <log_prefill> [evict_kb]
 * evict_kb>0: stream a buffer of that size through the caches before each receipt (untimed).
 */
#include <openssl/evp.h>
#include <openssl/ec.h>
#include <openssl/sha.h>
#include <openssl/rand.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <x86intrin.h>

static inline uint64_t tsc(void){ _mm_lfence(); uint64_t t=__rdtsc(); _mm_lfence(); return t; }
static int cmpu(const void*a,const void*b){uint64_t x=*(uint64_t*)a,y=*(uint64_t*)b;return x<y?-1:x>y;}

static void hex(const unsigned char*d,int n,char*o){static const char*h="0123456789abcdef";for(int i=0;i<n;i++){o[2*i]=h[d[i]>>4];o[2*i+1]=h[d[i]&15];}o[2*n]=0;}

/* RFC 9162 hashing with an append-only frontier */
static unsigned char frontier[64][32]; static uint64_t logsize=0;
static void node(const unsigned char*l,const unsigned char*r,unsigned char*o){
  unsigned char b[65]; b[0]=1; memcpy(b+1,l,32); memcpy(b+33,r,32); SHA256(b,65,o);}
static void leafhash(const unsigned char*d,size_t n,unsigned char*o){
  SHA256_CTX c; unsigned char z=0; SHA256_Init(&c); SHA256_Update(&c,&z,1); SHA256_Update(&c,d,n); SHA256_Final(o,&c);}
static void append(const unsigned char*h){ unsigned char cur[32]; memcpy(cur,h,32); int l=0;
  while(logsize>>l & 1){ node(frontier[l],cur,cur); l++; } memcpy(frontier[l],cur,32); logsize++; }
static void root(unsigned char*o){ int first=1; unsigned char r[32];
  for(int l=0;l<64;l++) if(logsize>>l&1){ if(first){memcpy(r,frontier[l],32);first=0;} else node(frontier[l],r,r);} memcpy(o,r,32);}

static size_t pae(const char*type,const unsigned char*body,size_t n,unsigned char*out){
  int k=sprintf((char*)out,"DSSEv1 %zu %s %zu ",strlen(type),type,n); memcpy(out+k,body,n); return k+n;}

static EVP_PKEY*key; static int is_ed=0;
static size_t sign(const unsigned char*m,size_t n,unsigned char*sig){
  EVP_MD_CTX*c=EVP_MD_CTX_new(); size_t sl=128;
  EVP_DigestSignInit(c,NULL,is_ed?NULL:EVP_sha256(),NULL,key);
  if(EVP_DigestSign(c,sig,&sl,m,n)!=1){fprintf(stderr,"sign fail\n");exit(1);} EVP_MD_CTX_free(c); return sl;}
static int verify(const unsigned char*m,size_t n,const unsigned char*sig,size_t sl){
  EVP_MD_CTX*c=EVP_MD_CTX_new(); EVP_DigestVerifyInit(c,NULL,is_ed?NULL:EVP_sha256(),NULL,key);
  int r=EVP_DigestVerify(c,sig,sl,m,n); EVP_MD_CTX_free(c); return r;}

enum {DIG,SER,SIGN,ENV,LEAF,ROOT,STH,TOTAL,VER,NST};
static const char*names[NST]={"digest","serialize","sign","envelope","leaf_hash","root","sth","total","verify"};

int main(int argc,char**argv){
  int N=atoi(argv[1]); size_t RQ=atol(argv[2]), RS=atol(argv[3]); int B=atoi(argv[4]);
  is_ed=!strcmp(argv[5],"ed25519"); long pre=atol(argv[6]); size_t EV=argc>7?atol(argv[7])*1024:0; volatile unsigned char*evb=EV?malloc(EV):NULL; if(EV) memset((void*)evb,1,EV);
  EVP_PKEY_CTX*kc=EVP_PKEY_CTX_new_id(is_ed?EVP_PKEY_ED25519:EVP_PKEY_EC,NULL); EVP_PKEY_keygen_init(kc);
  if(!is_ed) EVP_PKEY_CTX_set_ec_paramgen_curve_nid(kc,NID_X9_62_prime256v1);
  EVP_PKEY_keygen(kc,&key);
  unsigned char*req=malloc(RQ+1),*resp=malloc(RS+1); RAND_bytes(req,RQ); RAND_bytes(resp,RS);
  unsigned char h[32],pl[32],rt[32]; for(long i=0;i<pre;i++){ RAND_bytes(h,32); append(h);} /* pre-filled log */
  static char body[8192],envj[16384],sthj[1024]; static unsigned char p[16384],sig[128],b64b[12000],b64s[200];
  uint64_t*t[NST]; for(int s=0;s<NST;s++) t[s]=calloc(N,8);
  char rh[65],sh[65],ph[65]="",lh[65]; volatile int sink=0;
  for(int i=-200;i<N;i++){ /* 200 warm-up iterations discarded */
    if(EV){ unsigned s2=0; for(size_t q=0;q<EV;q+=64){ evb[q]++; s2+=evb[q]; } sink+=s2; }
    uint64_t a=tsc(),b,c;
    unsigned char d1[32],d2[32]; SHA256(req,RQ,d1); SHA256(resp,RS,d2); hex(d1,32,rh); hex(d2,32,sh);
    b=tsc(); if(i>=0)t[DIG][i]=b-a;
    int bl=snprintf(body,sizeof body,
      "{\"_type\":\"https://in-toto.io/Statement/v1\",\"predicate\":{\"axis_scores\":{\"accuracy\":0.91,\"fairness\":0.88,\"privacy\":0.95,\"safety\":0.93},"
      "\"decision\":\"authorize\",\"energy_wh_declared\":null,\"lambda\":0.9125,\"policy_id\":\"default\",\"prev_leaf\":\"%s\",\"sequence\":%llu,"
      "\"tau\":0.8,\"timestamp\":1765400000.123456},\"predicateType\":\"https://govrnix.com/attestation/governed-inference/v1\","
      "\"subject\":[{\"digest\":{\"sha256\":\"%s\"},\"name\":\"request\"},{\"digest\":{\"sha256\":\"%s\"},\"name\":\"response\"}]}",
      ph,(unsigned long long)logsize,rh,sh);
    c=tsc(); if(i>=0)t[SER][i]=c-b;
    size_t pn=pae("application/vnd.in-toto+json",(unsigned char*)body,bl,p); size_t sl=sign(p,pn,sig);
    b=tsc(); if(i>=0)t[SIGN][i]=b-c;
    EVP_EncodeBlock(b64b,(unsigned char*)body,bl); EVP_EncodeBlock(b64s,sig,sl);
    int el=snprintf(envj,sizeof envj,"{\"payload\":\"%s\",\"payloadType\":\"application/vnd.in-toto+json\",\"signatures\":[{\"keyid\":\"k1\",\"sig\":\"%s\"}]}",b64b,b64s);
    c=tsc(); if(i>=0)t[ENV][i]=c-b;
    leafhash((unsigned char*)envj,el,pl); append(pl); hex(pl,32,lh); memcpy(ph,lh,65);
    b=tsc(); if(i>=0)t[LEAF][i]=b-c;
    root(rt);
    c=tsc(); if(i>=0)t[ROOT][i]=c-b;
    if(((i%B)+B)%B==B-1){ char rx[65]; hex(rt,32,rx);
      int ql=snprintf(sthj,sizeof sthj,"{\"root_hash\":\"%s\",\"timestamp\":1765400000,\"tree_size\":%llu}",rx,(unsigned long long)logsize);
      size_t qn=pae("application/vnd.govrnix.sth+json",(unsigned char*)sthj,ql,p); sl=sign(p,qn,sig); }
    b=tsc(); if(i>=0){t[STH][i]=b-c; t[TOTAL][i]=b-a;}
    sink+=envj[3];
  }
  /* verifier side: ECDSA verify + leaf hash + inclusion proof of ceil(log2 n) node hashes */
  size_t pn=pae("application/vnd.in-toto+json",(unsigned char*)body,strlen(body),p); size_t sl=sign(p,pn,sig);
  int depth=0; while((1ULL<<depth)<logsize) depth++;
  for(int i=-100;i<N;i++){ uint64_t a=tsc(); sink+=verify(p,pn,sig,sl); leafhash((unsigned char*)envj,strlen(envj),pl);
    for(int k=0;k<depth;k++) node(frontier[k%20],pl,pl); uint64_t b=tsc(); if(i>=0)t[VER][i]=b-a; }
  printf("stage,median_cycles,p10,p90,mean\n");
  for(int s=0;s<NST;s++){ double m=0; for(int i=0;i<N;i++) m+=t[s][i]; m/=N; qsort(t[s],N,8,cmpu);
    printf("%s,%llu,%llu,%llu,%.1f\n",names[s],(unsigned long long)t[s][N/2],(unsigned long long)t[s][N/10],(unsigned long long)t[s][9*N/10],m);}
  fprintf(stderr,"envelope_bytes=%zu body_bytes=%zu log_size=%llu depth=%d sink=%d\n",strlen(envj),strlen(body),(unsigned long long)logsize,depth,sink);
  return 0;
}
