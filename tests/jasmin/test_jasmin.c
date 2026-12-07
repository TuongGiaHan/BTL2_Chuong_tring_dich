#include "tac.h"
#include "jasmin.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static void ins(TACProgram*p,const char*op,const char*a,const char*b,const char*r,ValueType t){TACInstruction*i=calloc(1,sizeof(*i));i->op=strdup(op);i->arg1=a?strdup(a):NULL;i->arg2=b?strdup(b):NULL;i->result=r?strdup(r):NULL;i->result_type=t;if(p->tail)p->tail->next=i;else p->head=i;p->tail=i;}
static int has(const char*path,const char*needle){FILE*f=fopen(path,"r");if(!f)return 0;char b[8192];size_t n=fread(b,1,sizeof(b)-1,f);b[n]=0;fclose(f);return strstr(b,needle)!=NULL;}
int main(void){TACProgram p;tac_init(&p);ins(&p,"=","7",NULL,"v1",TYPE_INT);ins(&p,"=","3",NULL,"v2",TYPE_INT);ins(&p,"+","v1","v2","t0",TYPE_INT);ins(&p,"=","t0",NULL,"v1",TYPE_INT);ins(&p,"<","v1","v2","t1",TYPE_BOOL);ins(&p,"ifFalse","t1",NULL,"L0",TYPE_UNKNOWN);ins(&p,"print","v1",NULL,NULL,TYPE_UNKNOWN);ins(&p,"label",NULL,NULL,"L0",TYPE_UNKNOWN);assert(jasmin_generate(&p,"tests/jasmin/generated_test.j","UPLProgram"));assert(has("tests/jasmin/generated_test.j",".method public static main([Ljava/lang/String;)V"));assert(has("tests/jasmin/generated_test.j","iadd"));assert(has("tests/jasmin/generated_test.j","if_icmplt"));assert(has("tests/jasmin/generated_test.j","println(I)V"));remove("tests/jasmin/generated_test.j");tac_free(&p);puts("Jasmin backend unit test passed.");return 0;}
