#include "jasmin.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

typedef struct Slot { char *name; ValueType type; int index; struct Slot *next; } Slot;
static Slot *slots;
static int next_slot;
static int fail(FILE *f, const char *msg) { if (f) fprintf(stderr, "Jasmin backend: %s\n", msg); return 0; }
static char *copystr(const char *s) { if (!s) return NULL; size_t n=strlen(s)+1; char *p=malloc(n); if(p) memcpy(p,s,n); return p; }
static Slot *find_slot(const char *name) { for(Slot*s=slots;s;s=s->next) if(!strcmp(s->name,name)) return s; return NULL; }
static Slot *add_slot(const char *name, ValueType type) {
    if (!name) return NULL;
    Slot *s = find_slot(name);
    if (s) { if (s->type == TYPE_UNKNOWN) s->type = type; return s; }
    s=calloc(1,sizeof(*s)); if(!s)return NULL; s->name=copystr(name); s->type=type==TYPE_UNKNOWN?TYPE_INT:type; s->index=next_slot; next_slot += s->type==TYPE_LONG?2:1; s->next=slots; slots=s; return s;
}
static int is_name(const char *s, char prefix) { if(!s||s[0]!=prefix||!isdigit((unsigned char)s[1]))return 0; for(const char*p=s+1;*p;p++)if(!isdigit((unsigned char)*p))return 0; return 1; }
static int is_string(const char *s) { return s && s[0]=='"' && s[strlen(s)-1]=='"'; }
static int parse_int(const char*s,long long *v);
static ValueType operand_type(const TACProgram *p,const char *x) {
    if(!x)return TYPE_UNKNOWN;
    if(is_string(x))return TYPE_STRING;
    { long long lit; if(parse_int(x,&lit)) return (lit<INT_MIN||lit>INT_MAX)?TYPE_LONG:TYPE_INT; } /* integer literal outside int range is a long */
    if(is_name(x,'v')) { int id=atoi(x+1); for(TACSymbol*s=p->symbols;s;s=s->next)if(s->symbol_id==id)return s->type; }
    if(is_name(x,'t')) { for(TACInstruction*i=p->head;i;i=i->next)if(i->result&&!strcmp(i->result,x)&&i->result_type!=TYPE_UNKNOWN)return i->result_type; }
    return TYPE_INT;
}
static ValueType dest_type(const TACProgram*p,const TACInstruction*i) { if(i->result_type!=TYPE_UNKNOWN)return i->result_type; return operand_type(p,i->result); }
static const char *loadop(ValueType t){return t==TYPE_LONG?"lload":t==TYPE_STRING?"aload":"iload";}
static const char *storeop(ValueType t){return t==TYPE_LONG?"lstore":t==TYPE_STRING?"astore":"istore";}
static int parse_int(const char*s,long long *v){ if (!s || (!isdigit((unsigned char)s[0]) && s[0] != '-')) return 0; char*e; errno=0; long long z=strtoll(s,&e,10); if(errno||*e)return 0;*v=z;return 1; }
static void emit_string(FILE*f,const char*s){ /* TAC string is quoted and C-style escaped. */
    fputc('"',f); for(size_t i=1;i<strlen(s)-1;i++){ unsigned char c=s[i]; if(c=='\\'&&i+1<strlen(s)-1){char n=s[++i]; if(n=='n')fputs("\\n",f);else if(n=='t')fputs("\\t",f);else if(n=='r')fputs("\\r",f);else if(n=='"')fputs("\\\"",f);else if(n=='\\')fputs("\\\\",f);else {fputc('\\',f);fputc(n,f);} } else if(c=='"')fputs("\\\"",f); else if(c=='\n')fputs("\\n",f); else fputc(c,f); } fputc('"',f);
}
static int load_value(FILE*f,const TACProgram*p,const char*x,ValueType expect){ long long v; if(!x)return 0; if(is_string(x)){fputs("  ldc ",f);emit_string(f,x);fputc('\n',f);return 1;} if(parse_int(x,&v)){ if(expect==TYPE_LONG)fprintf(f,"  ldc2_w %lld\n",v);else fprintf(f,"  ldc %lld\n",v);return 1; }
    Slot*s=find_slot(x); if(!s){ValueType t=operand_type(p,x);s=add_slot(x,t);} if(!s)return 0;
    fprintf(f,"  %s %d\n",loadop(s->type),s->index);
    if(expect==TYPE_LONG && s->type==TYPE_INT) fputs("  i2l\n",f);
    return 1; }
static int store_value(FILE*f,const char*x,ValueType t){Slot*s=find_slot(x);if(!s)s=add_slot(x,t);if(!s)return 0;fprintf(f,"  %s %d\n",storeop(s->type),s->index);return 1;}
static void jlabel(FILE*f,const char*name){fprintf(f,"TAC_%s",name?name:"L_missing");}
static const char *branchop(const char*op){if(!strcmp(op,"<"))return "if_icmplt";if(!strcmp(op,"<="))return "if_icmple";if(!strcmp(op,">"))return "if_icmpgt";if(!strcmp(op,">="))return "if_icmpge";if(!strcmp(op,"=="))return "if_icmpeq";if(!strcmp(op,"!="))return "if_icmpne";return NULL;}
static const char *longbranch(const char*op){if(!strcmp(op,"<"))return "iflt";if(!strcmp(op,"<="))return "ifle";if(!strcmp(op,">"))return "ifgt";if(!strcmp(op,">="))return "ifge";if(!strcmp(op,"=="))return "ifeq";if(!strcmp(op,"!="))return "ifne";return NULL;}
static int emit_compare(FILE*f,const TACProgram*p,const TACInstruction*i){ValueType a=operand_type(p,i->arg1),b=operand_type(p,i->arg2);int islong=a==TYPE_LONG||b==TYPE_LONG;const char*bo=branchop(i->op);const char*lo=longbranch(i->op);if(!bo)return fail(f,"unsupported comparison operator");if(!load_value(f,p,i->arg1,islong?TYPE_LONG:TYPE_INT)||!load_value(f,p,i->arg2,islong?TYPE_LONG:TYPE_INT))return 0;if(islong){fputs("  lcmp\n",f);fprintf(f,"  %s TAC_CMP_TRUE_%d\n",lo,i->result?atoi(i->result+1):0);}else fprintf(f,"  %s TAC_CMP_TRUE_%d\n",bo,i->result?atoi(i->result+1):0);fprintf(f,"  iconst_0\n  istore %d\n",find_slot(i->result)->index);fprintf(f,"  goto TAC_CMP_END_%d\n",i->result?atoi(i->result+1):0);fprintf(f,"TAC_CMP_TRUE_%d:\n  iconst_1\n  istore %d\nTAC_CMP_END_%d:\n",i->result?atoi(i->result+1):0,find_slot(i->result)->index,i->result?atoi(i->result+1):0);return 1;}
int jasmin_generate(const TACProgram*p,const char*path,const char*class_name){if(!p||!path)return 0;slots=NULL;next_slot=1; /* slot 0 reserved for String[] args */
    for(TACSymbol*s=p->symbols;s;s=s->next){char name[40];snprintf(name,sizeof(name),"v%d",s->symbol_id);if(!add_slot(name,s->type))return 0;}
    for(TACInstruction*i=p->head;i;i=i->next)if(i->result&&is_name(i->result,'t')){if(!add_slot(i->result,i->result_type))return 0;}
    FILE*f=fopen(path,"w");if(!f){perror("Cannot create Jasmin file");return 0;}const char*cn=class_name&&*class_name?class_name:"UPLProgram";
    fprintf(f,".class public %s\n.super java/lang/Object\n\n.method public static main([Ljava/lang/String;)V\n  .limit stack 64\n  .limit locals %d\n",cn,next_slot);
    /* Give every UPL variable a defined value so the JVM verifier never sees a load from an unassigned slot
       (e.g. `int x; print(x);`). Defaults: 0, 0L, "". */
    for(TACSymbol*sy=p->symbols;sy;sy=sy->next){char nm[40];snprintf(nm,sizeof(nm),"v%d",sy->symbol_id);Slot*sl=find_slot(nm);if(!sl)continue;
        if(sl->type==TYPE_LONG)fprintf(f,"  lconst_0\n  lstore %d\n",sl->index);
        else if(sl->type==TYPE_STRING)fprintf(f,"  ldc \"\"\n  astore %d\n",sl->index);
        else fprintf(f,"  iconst_0\n  istore %d\n",sl->index);}
    int ok=1;
    for(TACInstruction*i=p->head;i&&ok;i=i->next){ValueType t=dest_type(p,i);
        if(!strcmp(i->op,"label")){jlabel(f,i->result);fputs(":\n",f);}
        else if(!strcmp(i->op,"goto")){fputs("  goto ",f);jlabel(f,i->result);fputc('\n',f);}
        else if(!strcmp(i->op,"if")||!strcmp(i->op,"ifFalse")){if(!load_value(f,p,i->arg1,TYPE_BOOL)){ok=0;break;}fputs(!strcmp(i->op,"if")?"  ifne ":"  ifeq ",f);jlabel(f,i->result);fputc('\n',f);}
        else if(!strcmp(i->op,"print")){ValueType pt=operand_type(p,i->arg1);fputs("  getstatic java/lang/System/out Ljava/io/PrintStream;\n",f);if(!load_value(f,p,i->arg1,pt)){ok=0;break;}const char*sig=pt==TYPE_STRING?"(Ljava/lang/String;)V":pt==TYPE_LONG?"(J)V":"(I)V";fprintf(f,"  invokevirtual java/io/PrintStream/println%s\n",sig);}
        else if(!strcmp(i->op,"=")){if(!load_value(f,p,i->arg1,t)||!store_value(f,i->result,t))ok=0;}
        else if(!strcmp(i->op,"+")||!strcmp(i->op,"-")||!strcmp(i->op,"*")||!strcmp(i->op,"/")||!strcmp(i->op,"%")){int l=t==TYPE_LONG;const char*mn=!strcmp(i->op,"+")?"add":!strcmp(i->op,"-")?"sub":!strcmp(i->op,"*")?"mul":!strcmp(i->op,"/")?"div":"rem";if(!load_value(f,p,i->arg1,t)||!load_value(f,p,i->arg2,t))ok=0;else{fprintf(f,"  %c%s\n",l?'l':'i',mn);if(!store_value(f,i->result,t))ok=0;}}
        else if(branchop(i->op)){if(!emit_compare(f,p,i))ok=0;}
        else {fprintf(stderr,"Jasmin backend: unsupported TAC operation '%s'.\n",i->op);ok=0;}
    }
    fputs("  return\n.end method\n",f);if(fclose(f)!=0)ok=0;
    Slot*s=slots;while(s){Slot*nxt=s->next;free(s->name);free(s);s=nxt;}slots=NULL;
    return ok;
}