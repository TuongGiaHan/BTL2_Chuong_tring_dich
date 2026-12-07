#include "optimize.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct Constant { char *name; char *value; struct Constant *next; } Constant;
static char *copy_string(const char *s) { if (!s) return NULL; size_t n=strlen(s)+1; char *p=malloc(n); if(p) memcpy(p,s,n); return p; }
static int is_integer(const char *s, long long *value) { if(!s||!*s)return 0; errno=0; char *end=NULL; long long v=strtoll(s,&end,10); if(errno==ERANGE||end==s||*end!='\0')return 0; if(value)*value=v; return 1; }
static Constant *find_constant(Constant *list,const char *name){ for(;list;list=list->next)if(name&&!strcmp(list->name,name))return list; return NULL; }
static void set_constant(Constant **list,const char *name,const char *value){ if(!name)return; Constant *c=find_constant(*list,name); if(!value){Constant **link=list;while(*link&&strcmp((*link)->name,name))link=&(*link)->next;if(*link){c=*link;*link=c->next;free(c->name);free(c->value);free(c);}return;} if(!c){c=calloc(1,sizeof(*c));if(!c)return;c->name=copy_string(name);c->next=*list;*list=c;} char *v=copy_string(value);if(v){free(c->value);c->value=v;} }
static void clear_constants(Constant **list){while(*list){Constant*c=*list;*list=c->next;free(c->name);free(c->value);free(c);}}
static void substitute(char **operand,Constant *constants){if(!operand||!*operand)return;Constant*c=find_constant(constants,*operand);if(!c)return;char*v=copy_string(c->value);if(v){free(*operand);*operand=v;}}
static char *format_integer(long long value){char buf[64];snprintf(buf,sizeof(buf),"%lld",value);return copy_string(buf);}
static int fold_binary(const TACInstruction*i,long long a,long long b,long long*v){if(!i||!i->op)return 0;
 if(!strcmp(i->op,"+")){if(__builtin_add_overflow(a,b,v))return 0;}else if(!strcmp(i->op,"-")){if(__builtin_sub_overflow(a,b,v))return 0;}else if(!strcmp(i->op,"*")){if(__builtin_mul_overflow(a,b,v))return 0;}else if(!strcmp(i->op,"/")){if(!b||(a==LLONG_MIN&&b==-1))return 0;*v=a/b;}else if(!strcmp(i->op,"%")){if(!b||(a==LLONG_MIN&&b==-1))return 0;*v=a%b;}else if(!strcmp(i->op,"=="))*v=(a==b);else if(!strcmp(i->op,"!="))*v=(a!=b);else if(!strcmp(i->op,"<"))*v=(a<b);else if(!strcmp(i->op,"<="))*v=(a<=b);else if(!strcmp(i->op,">"))*v=(a>b);else if(!strcmp(i->op,">="))*v=(a>=b);else return 0;
 if (i->result_type == TYPE_INT && (*v < INT_MIN || *v > INT_MAX)) return 0;
 return 1;
}
void tac_optimize(TACProgram *program){if(!program)return;Constant*constants=NULL;for(TACInstruction*i=program->head;i;i=i->next){if(!strcmp(i->op,"label")||!strcmp(i->op,"goto")||!strcmp(i->op,"if")||!strcmp(i->op,"ifFalse")){if(strcmp(i->op,"label"))substitute(&i->arg1,constants);clear_constants(&constants);continue;}
 if(!strcmp(i->op,"=")){substitute(&i->arg1,constants);long long ignored;if(is_integer(i->arg1,&ignored))set_constant(&constants,i->result,i->arg1);else set_constant(&constants,i->result,NULL);continue;}
 if(!strcmp(i->op,"print")){substitute(&i->arg1,constants);continue;} substitute(&i->arg1,constants);substitute(&i->arg2,constants);long long a,b,v;
 if(is_integer(i->arg1,&a)&&is_integer(i->arg2,&b)&&fold_binary(i,a,b,&v)){char*literal=format_integer(v);char*equals=copy_string("=");if(literal&&equals){free(i->op);i->op=equals;free(i->arg2);i->arg2=NULL;free(i->arg1);i->arg1=literal;set_constant(&constants,i->result,i->arg1);}else{free(literal);free(equals);set_constant(&constants,i->result,NULL);}}else set_constant(&constants,i->result,NULL);}
 clear_constants(&constants);}
