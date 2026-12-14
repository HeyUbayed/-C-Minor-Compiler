#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
using namespace std;
namespace fs=std::filesystem;
struct Loc{string file; int line=1,col=1;};
struct Diag:runtime_error{string code; Loc loc; Diag(string c,Loc l,string m):runtime_error(m),code(c),loc(l){}};
struct Tok{string k,s;Loc p;};
static const set<string> kws={"int","void","if","else","while","for","break","continue","return"};
static const set<string> reserved={"alignas","alignof","auto","bool","case","char","const","constexpr","default","do","double","enum","extern","false","float","goto","inline","long","nullptr","register","restrict","short","signed","sizeof","static","static_assert","struct","switch","thread_local","true","typedef","typeof","typeof_unqual","union","unsigned","volatile","while","_Alignas","_Alignof","_Atomic","_BitInt","_Bool","_Complex","_Decimal128","_Decimal32","_Decimal64","_Generic","_Imaginary","_Noreturn","_Static_assert","_Thread_local"};
struct Lexer{
 string src,file; size_t i=0; int line=1,col=1; bool lineStart=true; vector<Tok> ts;
 Lexer(string s,string f):src(move(s)),file(move(f)){size_t start=0;int lineNo=1;while(start<src.size()){size_t e=src.find_first_of("\r\n",start);if(e==string::npos)e=src.size();if(e-start>2048)throw Diag("LIMIT_ERROR",{file,lineNo,2049},"source line exceeds 2048 characters");if(e==src.size())break;start=e+1;if(src[e]=='\r'&&start<src.size()&&src[start]=='\n')start++;lineNo++;}}
 char peek(size_t n=0){return i+n<src.size()?src[i+n]:'\0';}
 void adv(){if(peek()=='\r'&&peek(1)=='\n'){i+=2;line++;col=1;lineStart=true;}else if(peek()=='\n'){i++;line++;col=1;lineStart=true;}else{i++;col++;}}
 Loc pos(){return {file,line,col};}
 [[noreturn]] void err(string c,Loc p,string m){throw Diag(c,p,m);}
 vector<Tok> run(){
  while(i<src.size()){
   char c=peek(); if(c=='\r'&&peek(1)!='\n')err("LEXICAL_ERROR",pos(),"bare CR is not a supported line ending; use LF or CRLF"); if(c==' '||c=='\t'||c=='\v'||c=='\f'||c=='\r'||c=='\n'){adv();continue;}
   Loc p=pos();
   if(c=='/'&&peek(1)=='/'){while(i<src.size()&&peek()!='\n'&&peek()!='\r'){if((unsigned char)peek()>=128)err("LEXICAL_ERROR",pos(),"non-ASCII source character is not supported");adv();}continue;}
   if(c=='/'&&peek(1)=='*'){adv();adv();bool ok=false;while(i<src.size()){if(peek()=='*'&&peek(1)=='/'){adv();adv();ok=true;break;}if((unsigned char)peek()>=128)err("LEXICAL_ERROR",pos(),"non-ASCII source character is not supported");if(peek()=='\r'&&peek(1)!='\n')err("LEXICAL_ERROR",pos(),"bare CR is not a supported line ending; use LF or CRLF");adv();}if(!ok)err("LEXICAL_ERROR",p,"unterminated block comment");continue;}
   if((c=='#'||(c=='%'&&peek(1)==':'))&&lineStart){err("UNSUPPORTED_PREPROCESSING_DIRECTIVE",p,"preprocessing directives are not part of C Minor");}
   if(c=='\\'&&(peek(1)=='\n'||(peek(1)=='\r'&&peek(2)=='\n')))err("UNSUPPORTED_LINE_SPLICING",p,"backslash-newline line splicing is not supported");
   if((unsigned char)c>=128)err("LEXICAL_ERROR",p,"non-ASCII source character is not supported");
   lineStart=false;
   if(isalpha((unsigned char)c)||c=='_') {size_t b=i;while(isalnum((unsigned char)peek())||peek()=='_')adv();string s=src.substr(b,i-b);if(reserved.count(s)&&!kws.count(s))err("UNSUPPORTED_FEATURE",p,"reserved word '"+s+"' is outside C Minor");ts.push_back({kws.count(s)?s:"id",s,p});continue;}
   if(isdigit((unsigned char)c)){size_t b=i;if(c=='0'){adv();if(isdigit((unsigned char)peek())||isalpha((unsigned char)peek())||peek()=='_'||peek()=='.')err("UNSUPPORTED_FEATURE",p,"malformed or unsupported integer literal");}else{while(isdigit((unsigned char)peek()))adv();if(isalpha((unsigned char)peek())||peek()=='.'||peek()=='_')err("UNSUPPORTED_FEATURE",p,"malformed or unsupported integer literal");}string s=src.substr(b,i-b);try{if(stoll(s)>2147483647LL)err("UNSUPPORTED_FEATURE",p,"integer literal exceeds 2147483647");}catch(const out_of_range&){err("UNSUPPORTED_FEATURE",p,"integer literal exceeds 2147483647");}ts.push_back({"num",s,p});continue;}
   if(c=='"'||c=='\'')err("UNSUPPORTED_FEATURE",p,"string and character literals are not supported");
   string two;two+=c;two+=peek(1);if(two=="++"||two=="--"||two=="+="||two=="-="||two=="*="||two=="/="||two=="%="||two=="<<"||two==">>"||two=="&="||two=="|="||two=="^="||two=="->"||two=="||"||two=="&&"||two=="<="||two==">="||two=="=="||two=="!="){if(two=="++"||two=="--"||two=="+="||two=="-="||two=="*="||two=="/="||two=="%="||two=="<<"||two==">>"||two=="&="||two=="|="||two=="^="||two=="->")err("UNSUPPORTED_FEATURE",p,"unsupported operator '"+two+"'");adv();adv();ts.push_back({two,two,p});continue;}
   if(string("(){};, +-*/%<>!= =" ).find(c)!=string::npos){adv();string s(1,c);if(c==' ')continue;ts.push_back({s,s,p});continue;}
   if(c=='#'||c=='%') err("LEXICAL_ERROR",p,"directive marker is only recognized at the beginning of a source line");
   if(c=='&'||c=='|'||c=='?'||c==':'||c=='['||c==']'||c=='.'||c=='~'||c=='^') err("UNSUPPORTED_FEATURE",p,"unsupported token '"+string(1,c)+"'");
   err("LEXICAL_ERROR",p,"unknown source character '"+string(1,c)+"'");
  }
  ts.push_back({"eof","",{file,line,col}});return ts;
 }
};
struct Expr{string kind,op,name,resultType="int";bool modifiableLvalue=false;int val=0,id=-1;Loc p,end;vector<unique_ptr<Expr>> a;};
struct Stmt{string kind;Loc p,end;int id=-1;string name;unique_ptr<Expr> e,e2,e3;vector<unique_ptr<Stmt>> ss;};
struct Param{string name;Loc p;int id=-1;};
struct Func{string ret,name;Loc p,end;vector<Param> params;bool proto=false;unique_ptr<Stmt> body;};
struct Parser{
 vector<Tok> t;size_t i=0;Tok previous;bool hasPrevious=false;Tok& q(){return t[i];}bool is(string s){return q().k==s;}Tok take(){previous=t[i++];hasPrevious=true;return previous;}Loc endLoc(){Loc e=hasPrevious?previous.p:q().p;if(hasPrevious)e.col+=(int)previous.s.size();return e;}bool eat(string s){if(is(s)){take();return true;}return false;}Tok need(string s){if(!is(s))throw Diag("SYNTAX_ERROR",q().p,"expected '"+s+"', found '"+q().s+"'");return take();}
 int blockDepth=0,exprDepth=0; vector<int> blockLocalCounts; Parser(vector<Tok>x):t(move(x)){}
 unique_ptr<Expr> node(string k,Loc p){auto x=make_unique<Expr>();x->kind=k;x->p=p;x->end=p;return x;}
 unique_ptr<Stmt> stmt(string k,Loc p){auto x=make_unique<Stmt>();x->kind=k;x->p=p;x->end=p;return x;}
 string typ(){if(eat("int"))return"int";if(eat("void"))return"void";throw Diag("SYNTAX_ERROR",q().p,"expected return type");}
 vector<Param> params(bool proto){vector<Param> v;if(eat("void"))return v;do{need("int");Param p;if(is("id")){auto z=take();p.name=z.s;p.p=z.p;}else if(!proto)throw Diag("SYNTAX_ERROR",q().p,"parameter name required in definition");v.push_back(p);if(v.size()>6)throw Diag("LIMIT_ERROR",q().p,"maximum six parameters");}while(eat(","));return v;}
 unique_ptr<Stmt> block(){if(++blockDepth>16)throw Diag("LIMIT_ERROR",q().p,"block nesting exceeds 16 levels");Tok b=need("{");auto s=stmt("block",b.p);blockLocalCounts.push_back(0);while(!is("}")&&!is("eof")){if(is("int")&&++blockLocalCounts.back()>64)throw Diag("LIMIT_ERROR",q().p,"more than 64 local declarations in one block");s->ss.push_back(is("int")?decl():statement());}need("}");s->end=endLoc();blockLocalCounts.pop_back();blockDepth--;return s;}
 unique_ptr<Stmt> decl(){Tok p=need("int"),n=need("id");auto s=stmt("decl",p.p);s->name=n.s;if(eat("="))s->e=assign();need(";");s->end=endLoc();return s;}
 unique_ptr<Stmt> statement(){Tok p=q();if(is("{"))return block();if(eat(";")){auto s=stmt("empty",p.p);s->end=endLoc();return s;}if(eat("if")){auto s=stmt("if",p.p);need("(");s->e=assign();need(")");s->ss.push_back(statement());if(eat("else"))s->ss.push_back(statement());s->end=s->ss.back()->end;return s;}if(eat("while")){auto s=stmt("while",p.p);need("(");s->e=assign();need(")");s->ss.push_back(statement());s->end=s->ss.back()->end;return s;}if(eat("for")){auto s=stmt("for",p.p);need("(");if(is("int")){if(!blockLocalCounts.empty()&&++blockLocalCounts.back()>64)throw Diag("LIMIT_ERROR",q().p,"more than 64 local declarations in one block");s->ss.push_back(decl());}else{auto init=stmt("expr",q().p);if(!is(";"))init->e=assign();need(";");init->end=endLoc();s->ss.push_back(move(init));}if(!is(";"))s->e=assign();need(";");if(!is(")"))s->e2=assign();need(")");s->ss.push_back(statement());s->end=s->ss.back()->end;return s;}if(eat("break")){need(";");auto s=stmt("break",p.p);s->end=endLoc();return s;}if(eat("continue")){need(";");auto s=stmt("continue",p.p);s->end=endLoc();return s;}if(eat("return")){auto s=stmt("return",p.p);if(!is(";"))s->e=assign();need(";");s->end=endLoc();return s;}auto s=stmt("expr",p.p);if(!is(";"))s->e=assign();need(";");s->end=endLoc();return s;}
 unique_ptr<Expr> primary(){Tok p=q();if(eat("num")){auto x=node("num",p.p);x->val=stoi(p.s);x->end=endLoc();return x;}if(eat("id")){auto x=node("id",p.p);x->name=p.s;if(eat("(")){if(++exprDepth>16)throw Diag("LIMIT_ERROR",p.p,"expression nesting exceeds 16 levels");x->kind="call";if(!is(")")){do{x->a.push_back(assign());}while(eat(","));}need(")");x->end=endLoc();exprDepth--;}else x->end=endLoc();return x;}if(eat("(")){if(++exprDepth>16)throw Diag("LIMIT_ERROR",p.p,"expression nesting exceeds 16 levels");auto x=assign();need(")");x->p=p.p;x->end=endLoc();exprDepth--;return x;}throw Diag("SYNTAX_ERROR",q().p,"expected expression");}
 unique_ptr<Expr> unary(){if(is("+")||is("-")||is("!")){Tok p=take();if(++exprDepth>16)throw Diag("LIMIT_ERROR",p.p,"expression nesting exceeds 16 levels");auto x=node("unary",p.p);x->op=p.k;x->a.push_back(unary());x->end=x->a[0]->end;exprDepth--;return x;}return primary();}
 unique_ptr<Expr> bin(unique_ptr<Expr>(Parser::*next)(),set<string> ops){auto x=(this->*next)();while(ops.count(q().k)){Tok o=take();auto n=node("binary",x->p);n->op=o.k;n->a.push_back(move(x));n->a.push_back((this->*next)());n->end=n->a[1]->end;x=move(n);}return x;}
 unique_ptr<Expr> mul(){return bin(&Parser::unary,{"*","/","%"});}unique_ptr<Expr> add(){return bin(&Parser::mul,{"+","-"});}unique_ptr<Expr> rel(){return bin(&Parser::add,{"<","<=",">",">="});}unique_ptr<Expr> eq(){return bin(&Parser::rel,{"==","!="});}unique_ptr<Expr> land(){return bin(&Parser::eq,{"&&"});}unique_ptr<Expr> lor(){return bin(&Parser::land,{"||"});}
 unique_ptr<Expr> assign(){auto x=lor();if(eat("=")){if(++exprDepth>16)throw Diag("LIMIT_ERROR",x->p,"expression nesting exceeds 16 levels");auto n=node("assign",x->p);n->a.push_back(move(x));n->a.push_back(assign());n->end=n->a[1]->end;exprDepth--;return n;}return x;}
 vector<Func> parse(){vector<Func> fs;while(!is("eof")){Func f;f.p=q().p;f.ret=typ();f.name=need("id").s;need("(");if(is("void")){take();}else if(!is(")"))f.params=params(true);else throw Diag("SYNTAX_ERROR",q().p,"use (void) for a zero-parameter function declaration or definition");need(")");if(eat(";")){f.proto=true;f.end=endLoc();}else{f.proto=false;f.body=block();f.end=f.body->end;}fs.push_back(move(f));}if(fs.empty())throw Diag("SYNTAX_ERROR",q().p,"translation unit must contain a function");return fs;}
};
struct Sym{int id;string name,kind,scope;Loc p;string ret;vector<string> params;bool defined=false;};
struct ResolvedUse{string name;int symbolId;Loc p;};
struct Sem{
 vector<Func>& fs;vector<Sym> syms;vector<ResolvedUse> resolvedUses;map<string,int> funcs;set<string> visibleFunctions;vector<map<string,int>> scopes;vector<string> scopeNames;int scopeCounter=0;int next=0,loops=0;string currentRet;Func* cur=nullptr;
 Sem(vector<Func>&f):fs(f){}
 [[noreturn]] void error(string c,Loc p,string m){throw Diag(c,p,m);}
 int add(string n,string k,Loc p){if(scopes.back().count(n)){const Sym&old=syms[scopes.back().at(n)];error("NAME_ERROR",p,"duplicate declaration of '"+n+"' in the same scope; previous declaration at "+old.p.file+":"+to_string(old.p.line)+":"+to_string(old.p.col));}int id=next++;scopes.back()[n]=id;Sym x{};x.id=id;x.name=n;x.kind=k;x.scope=scopeNames.back();x.p=p;syms.push_back(move(x));return id;}
 void push(string label="scope"){scopes.emplace_back();scopeNames.push_back(label+"#"+to_string(scopeCounter++));}void pop(){scopes.pop_back();scopeNames.pop_back();}
 int lookup(string n,Loc p){for(auto it=scopes.rbegin();it!=scopes.rend();++it)if(it->count(n))return it->at(n);if(funcs.count(n))error("TYPE_ERROR",p,"function name '"+n+"' is not an integer object");error("NAME_ERROR",p,"undeclared identifier '"+n+"'");}
 void expr(Expr&x,bool value=true){
  x.resultType="int";x.modifiableLvalue=false;
  if(x.kind=="num")return;
  if(x.kind=="id"){x.id=lookup(x.name,x.p);x.modifiableLvalue=true;resolvedUses.push_back({x.name,x.id,x.p});return;}
  if(x.kind=="call"){
   for(auto sc=scopes.rbegin();sc!=scopes.rend();++sc)if(sc->count(x.name))error("CALL_ERROR",x.p,"identifier '"+x.name+"' resolves to a local object, not a function");
   auto it=funcs.find(x.name);if(it==funcs.end()||!visibleFunctions.count(x.name))error("CALL_ERROR",x.p,"call to function '"+x.name+"' before a visible declaration");
   Sym &s=syms[it->second];if(x.a.size()!=s.params.size())error("CALL_ERROR",x.p,"wrong argument count for '"+x.name+"'");
   for(auto&a:x.a) expr(*a);
   x.resultType=s.ret;x.id=it->second;resolvedUses.push_back({x.name,x.id,x.p});
   if(s.ret=="void"&&value) error("TYPE_ERROR",x.p,"void function call cannot be used as a value");
   return;
  }
  if(x.kind=="assign"){Expr&l=*x.a[0];if(l.kind!="id")error("TYPE_ERROR",l.p,"assignment requires a modifiable identifier lvalue");expr(l);if(!l.modifiableLvalue)error("TYPE_ERROR",l.p,"assignment target is not a modifiable int lvalue");expr(*x.a[1]);x.id=l.id;return;}
  for(auto&a:x.a) expr(*a);
  x.resultType="int";x.modifiableLvalue=false;
 }
 void stmtcheck(Stmt&s){if(s.kind=="block"){push("block");for(auto&z:s.ss)stmtcheck(*z);pop();}else if(s.kind=="decl"){s.id=add(s.name,"variable",s.p);if(s.e)expr(*s.e);}else if(s.kind=="expr"){if(s.e)expr(*s.e,false);}else if(s.kind=="if"){expr(*s.e);for(auto&z:s.ss)stmtcheck(*z);}else if(s.kind=="while"){expr(*s.e);loops++;stmtcheck(*s.ss[0]);loops--;}else if(s.kind=="for"){push("for");if(s.ss[0]->kind=="decl")stmtcheck(*s.ss[0]);else if(s.ss[0]->e)expr(*s.ss[0]->e,false);if(s.e)expr(*s.e);if(s.e2)expr(*s.e2,false);loops++;stmtcheck(*s.ss[1]);loops--;pop();}else if(s.kind=="break"||s.kind=="continue"){if(!loops)error("CONTROL_FLOW_ERROR",s.p,s.kind+" used outside a loop");}else if(s.kind=="return"){if(currentRet=="int"&&!s.e)error("RETURN_ERROR",s.p,"int function must return an int expression");if(currentRet=="void"&&s.e)error("RETURN_ERROR",s.p,"void function cannot return a value");if(s.e)expr(*s.e);} }
 void run(){for(auto&f:fs){auto it=funcs.find(f.name);if(it==funcs.end()){int id=syms.size();funcs[f.name]=id;Sym s{(int)id,f.name,"function","file",f.p,f.ret,{},!f.proto};for(size_t j=0;j<f.params.size();++j)s.params.push_back("int");syms.push_back(s);}else{Sym&s=syms[it->second];if(s.ret!=f.ret||s.params.size()!=f.params.size())error("CALL_ERROR",f.p,"incompatible declaration of function '"+f.name+"'; previous declaration at "+s.p.file+":"+to_string(s.p.line)+":"+to_string(s.p.col));if(!f.proto&&s.defined)error("NAME_ERROR",f.p,"multiple definitions of function '"+f.name+"'; previous declaration at "+s.p.file+":"+to_string(s.p.line)+":"+to_string(s.p.col));if(!f.proto)s.defined=true;}}
  if(funcs.size()>32) error("LIMIT_ERROR",fs[0].p,"maximum 32 distinct user-defined functions");
  next=(int)syms.size(); int mains=0;for(auto&f:fs){visibleFunctions.insert(f.name);if(f.proto)continue;if(f.name=="main"){mains++;if(f.ret!="int"||!f.params.empty())error("RETURN_ERROR",f.p,"main must be exactly int main(void)");}currentRet=f.ret;cur=&f;push("function-parameters");for(auto&p:f.params){if(p.name.empty())error("SYNTAX_ERROR",p.p,"definition parameters require names");p.id=add(p.name,"parameter",p.p);}if(f.body->ss.empty()&&f.ret=="int")error("RETURN_ERROR",f.p,"int function requires a final top-level return");if(f.ret=="int"){auto&last=f.body->ss.back();if(last->kind!="return"||!last->e)error("RETURN_ERROR",last->p,"last top-level item of int function must be return expression");}for(auto&item:f.body->ss)stmtcheck(*item);pop();}
  if(mains!=1) error("RETURN_ERROR",fs[0].p,"exactly one definition of int main(void) is required");
  for(auto&s:syms) if(s.kind=="function"&&!s.defined) error("NAME_ERROR",s.p,"function '"+s.name+"' was declared but never defined");
 }
};
void dumpExpr(Expr&x,ostream&o,int d=0){string pad(d,' ');o<<pad<<x.kind;if(x.kind=="num")o<<" "<<x.val;if(x.kind=="id")o<<" "<<x.name<<" [symbol="<<x.id<<"]";if(x.kind=="call")o<<" "<<x.name<<" [function="<<x.id<<"]";if(x.kind=="binary"||x.kind=="unary")o<<" '"<<x.op<<"'";o<<" [type="<<x.resultType<<", lvalue="<<(x.modifiableLvalue?"yes":"no")<<"] @"<<x.p.line<<":"<<x.p.col<<"-"<<x.end.line<<":"<<x.end.col<<"\n";for(auto&a:x.a)dumpExpr(*a,o,d+2);}
void dumpStmt(Stmt&s,ostream&o,int d=0){string p(d,' ');o<<p<<s.kind;if(s.kind=="decl")o<<" "<<s.name<<" [symbol="<<s.id<<"]";o<<" @"<<s.p.line<<":"<<s.p.col<<"-"<<s.end.line<<":"<<s.end.col<<"\n";if(s.e)dumpExpr(*s.e,o,d+2);if(s.e2)dumpExpr(*s.e2,o,d+2);if(s.e3)dumpExpr(*s.e3,o,d+2);for(auto&x:s.ss)dumpStmt(*x,o,d+2);}
void dumpAST(vector<Func>&fs,ostream&o){o<<"Program\n";for(auto&f:fs){o<<"  Function "<<f.ret<<" "<<f.name<<(f.proto?" prototype":" definition")<<" @"<<f.p.line<<":"<<f.p.col<<"-"<<f.end.line<<":"<<f.end.col<<"\n";for(auto&p:f.params)o<<"    Parameter int "<<(p.name.empty()?"<unnamed>":p.name)<<" [symbol="<<p.id<<"]\n";if(f.body)dumpStmt(*f.body,o,4);}}
struct IRInst{string op,d,a,b,extra;vector<string> args;};
struct IRFunc{string name,ret;vector<pair<int,string>> params;vector<IRInst> code;set<int> vars,temps;};
struct IRGen{
 vector<Sym>& syms; IRGen(vector<Sym>&s):syms(s){}
 int temp=0,label=0;IRFunc f;vector<pair<string,string>> breaks,continues;
 bool terminated(){return !f.code.empty()&&(f.code.back().op=="ret"||f.code.back().op=="br"||f.code.back().op=="cbr");}void sequence(vector<unique_ptr<Stmt>>&xs){for(auto&x:xs){if(terminated())emit("label",lab());stmt(*x);}}
 string t(){string s="t"+to_string(temp++);f.temps.insert(stoi(s.substr(1)));return s;}string v(int id){f.vars.insert(id);return "v"+to_string(id);}string lab(){return "L"+to_string(label++);}void emit(string op,string d="",string a="",string b="",string ex="",vector<string>args={}){f.code.push_back({op,d,a,b,ex,args});}
 string snapshot(string value){string saved=t();emit("copy",saved,value);return saved;}
 string expr(Expr&x){if(x.kind=="num"){string z=t();emit("const",z,to_string(x.val));return z;}if(x.kind=="id")return v(x.id);if(x.kind=="assign"){string r=expr(*x.a[1]);emit("copy",v(x.id),r);return v(x.id);}if(x.kind=="call"){vector<string>a;for(auto&z:x.a){string value=expr(*z);a.push_back(snapshot(value));}string d="";if(x.id>=0&&syms[x.id].ret=="int")d=t();emit("call",d,x.name,"","",a);return d.empty()?"0":d;}if(x.kind=="unary"){string a=expr(*x.a[0]),d=t();emit("unary",d,a,"",x.op);return d;}if(x.kind=="binary"&&(x.op=="&&"||x.op=="||")){string d=t(),rhs=lab(),shortPath=lab(),end=lab();string l=expr(*x.a[0]);if(x.op=="&&")emit("cbr","",l,rhs,shortPath);else emit("cbr","",l,shortPath,rhs);emit("label",shortPath);emit("const",d,x.op=="&&"?"0":"1");emit("br","",end);emit("label",rhs);string r=expr(*x.a[1]);emit("bool",d,r);emit("br","",end);emit("label",end);return d;}
 if(x.kind=="binary"){string left=expr(*x.a[0]);string a=snapshot(left);string right=expr(*x.a[1]);string b=snapshot(right);string d=t();emit("bin",d,a,b,x.op);return d;}return "0";}
 void stmt(Stmt&s){if(s.kind=="block"){sequence(s.ss);}else if(s.kind=="decl"){string dst=v(s.id);if(s.e)emit("copy",dst,expr(*s.e));}else if(s.kind=="expr"){if(s.e)expr(*s.e);}else if(s.kind=="empty"){}else if(s.kind=="return"){emit("ret","",s.e?expr(*s.e):"");}else if(s.kind=="break"){emit("br","",breaks.back().first);}else if(s.kind=="continue"){emit("br","",continues.back().first);}else if(s.kind=="if"){string yes=lab(),no=lab(),end=lab(),c=expr(*s.e);emit("cbr","",c,yes,s.ss.size()>1?no:end);emit("label",yes);stmt(*s.ss[0]);if(s.ss.size()>1&&!terminated())emit("br","",end);if(s.ss.size()>1){emit("label",no);stmt(*s.ss[1]);}emit("label",end);}else if(s.kind=="while"){string cond=lab(),body=lab(),end=lab();emit("br","",cond);emit("label",cond);string c=expr(*s.e);emit("cbr","",c,body,end);emit("label",body);breaks.push_back({end,end});continues.push_back({cond,cond});stmt(*s.ss[0]);continues.pop_back();breaks.pop_back();if(!terminated())emit("br","",cond);emit("label",end);}else if(s.kind=="for"){auto&init=*s.ss[0];if(init.kind=="decl")stmt(init);else if(init.e)expr(*init.e);string cond=lab(),body=lab(),update=lab(),end=lab();emit("br","",cond);emit("label",cond);if(s.e){string c=expr(*s.e);emit("cbr","",c,body,end);}else emit("br","",body);emit("label",body);breaks.push_back({end,end});continues.push_back({update,update});stmt(*s.ss[1]);continues.pop_back();breaks.pop_back();if(!terminated())emit("br","",update);emit("label",update);if(s.e2)expr(*s.e2);emit("br","",cond);emit("label",end);}}
 IRFunc run(Func&fn){f={};f.name=fn.name;f.ret=fn.ret;for(auto&p:fn.params){f.params.push_back({p.id,p.name});v(p.id);}sequence(fn.body->ss);return move(f);}
};
// Short-circuit is emitted using explicit branch-specific constants.
struct Lower{
 vector<Sym>&syms;map<string,string> returns;
 Lower(vector<Sym>&s,map<string,string> r):syms(s),returns(move(r)){}
 string llvmType(string r){return r=="void"?"void":"i32";}
 string generate(IRFunc&f){ostringstream o;o<<"define "<<llvmType(f.ret)<<" @"<<f.name<<"(";for(size_t i=0;i<f.params.size();i++){if(i)o<<", ";o<<"i32 %arg"<<i;}o<<") {\nentry:\n";
  for(int id:f.vars) o<<"  %v"<<id<<" = alloca i32\n";
  for(int id:f.temps) o<<"  %t"<<id<<" = alloca i32\n";
  for(size_t i=0;i<f.params.size();i++)o<<"  store i32 %arg"<<i<<", ptr %v"<<f.params[i].first<<"\n";
  auto load=[&](string x){if(!x.empty()&&(x[0]=='v'||x[0]=='t')){o<<"  %load"<<loadCounter++<<" = load i32, ptr %"<<x<<"\n";return string("%load")+to_string(loadCounter-1);}return x;};
  bool terminated=false;for(auto&in:f.code){if(in.op=="label"){if(!terminated)o<<"  br label %"<<in.d<<"\n";o<<in.d<<":\n";terminated=false;}else if(in.op=="const"){o<<"  store i32 "<<in.a<<", ptr %"<<in.d<<"\n";}else if(in.op=="copy"){string a=load(in.a);o<<"  store i32 "<<a<<", ptr %"<<in.d<<"\n";}else if(in.op=="bool"){string a=load(in.a),r=tmpReg(),z=tmpReg();o<<"  "<<r<<" = icmp ne i32 "<<a<<", 0\n  "<<z<<" = zext i1 "<<r<<" to i32\n  store i32 "<<z<<", ptr %"<<in.d<<"\n";}else if(in.op=="unary"){string a=load(in.a),r=tmpReg();if(in.extra=="+")o<<"  "<<r<<" = add i32 0, "<<a<<"\n";else if(in.extra=="-")o<<"  "<<r<<" = sub i32 0, "<<a<<"\n";else{o<<"  "<<r<<" = icmp eq i32 "<<a<<", 0\n";string z=tmpReg();o<<"  "<<z<<" = zext i1 "<<r<<" to i32\n";r=z;}o<<"  store i32 "<<r<<", ptr %"<<in.d<<"\n";}else if(in.op=="bin"){string a=load(in.a),b=load(in.b),r=tmpReg();string op=in.extra;if(op=="+")o<<"  "<<r<<" = add i32 "<<a<<", "<<b<<"\n";else if(op=="-")o<<"  "<<r<<" = sub i32 "<<a<<", "<<b<<"\n";else if(op=="*")o<<"  "<<r<<" = mul i32 "<<a<<", "<<b<<"\n";else if(op=="/")o<<"  "<<r<<" = sdiv i32 "<<a<<", "<<b<<"\n";else if(op=="%")o<<"  "<<r<<" = srem i32 "<<a<<", "<<b<<"\n";else{string pred=op=="<"?"slt":op=="<="?"sle":op==">"?"sgt":op==">="?"sge":op=="=="?"eq":"ne";o<<"  "<<r<<" = icmp "<<pred<<" i32 "<<a<<", "<<b<<"\n";string z=tmpReg();o<<"  "<<z<<" = zext i1 "<<r<<" to i32\n";r=z;}o<<"  store i32 "<<r<<", ptr %"<<in.d<<"\n";}else if(in.op=="call"){string rt=returns[in.a];vector<string>args;for(auto&a:in.args)args.push_back(load(a));string r="";if(rt=="void")o<<"  call void @"<<in.a<<"(";else{r=tmpReg();o<<"  "<<r<<" = call i32 @"<<in.a<<"(";}for(size_t j=0;j<args.size();j++){if(j)o<<", ";o<<"i32 "<<args[j];}o<<")\n";if(!in.d.empty())o<<"  store i32 "<<r<<", ptr %"<<in.d<<"\n";}else if(in.op=="br"){o<<"  br label %"<<in.a<<"\n";terminated=true;}else if(in.op=="cbr"){string a=load(in.a),r=tmpReg();o<<"  "<<r<<" = icmp ne i32 "<<a<<", 0\n  br i1 "<<r<<", label %"<<in.b<<", label %"<<in.extra<<"\n";terminated=true;}else if(in.op=="ret"){if(f.ret=="void")o<<"  ret void\n";else{string rv=load(in.a);o<<"  ret i32 "<<rv<<"\n";}terminated=true;}}
  if(!terminated) o<<(f.ret=="void"?"  ret void\n":"  ret i32 0\n");
  o<<"}\n";return o.str();}
 private:int loadCounter=0,regCounter=0;string tmpReg(){return "%r"+to_string(regCounter++);}
};
static string readFile(string p){ifstream in(p,ios::binary);if(!in)throw Diag("IO_ERROR",{p,1,1},"cannot open input file");ostringstream s;s<<in.rdbuf();if(in.bad())throw Diag("IO_ERROR",{p,1,1},"failed while reading input file");if(s.str().size()>32768)throw Diag("LIMIT_ERROR",{p,1,1},"source exceeds 32 KiB implementation limit");return s.str();}
static void writeFile(string p,string data){ofstream o(p,ios::binary);if(!o)throw Diag("IO_ERROR",{p,1,1},"cannot write output file '"+p+"'");o<<data;if(!o)throw Diag("IO_ERROR",{p,1,1},"failed writing output file '"+p+"'");}
static int runProc(const vector<string>&args,string&output,int timeoutSeconds=30){
 if(args.empty()){output="empty external command";return 127;}
 int pipefd[2];if(pipe(pipefd)){output=string("pipe failed: ")+strerror(errno);return 127;}
 pid_t pid=fork();
 if(pid<0){output=string("fork failed: ")+strerror(errno);close(pipefd[0]);close(pipefd[1]);return 127;}
 if(pid==0){dup2(pipefd[1],STDOUT_FILENO);dup2(pipefd[1],STDERR_FILENO);close(pipefd[0]);close(pipefd[1]);vector<char*>av;for(const auto&arg:args)av.push_back(const_cast<char*>(arg.c_str()));av.push_back(nullptr);execvp(av[0],av.data());_exit(127);}
 close(pipefd[1]);int flags=fcntl(pipefd[0],F_GETFL,0);if(flags>=0)fcntl(pipefd[0],F_SETFL,flags|O_NONBLOCK);
 bool eof=false,exited=false,timedOut=false;int status=0;auto deadline=chrono::steady_clock::now()+chrono::seconds(timeoutSeconds);char buf[4096];
 while(!eof||!exited){
  pollfd fd{pipefd[0],static_cast<short>(POLLIN|POLLHUP|POLLERR),0};int pr=poll(&fd,1,100);
  if(pr<0&&errno!=EINTR){output+=string("poll failed: ")+strerror(errno);}
  if(pr>0&&(fd.revents&(POLLIN|POLLHUP|POLLERR))){while(true){ssize_t n=read(pipefd[0],buf,sizeof(buf));if(n>0)output.append(buf,static_cast<size_t>(n));else if(n==0){eof=true;break;}else if(errno==EINTR)continue;else if(errno==EAGAIN||errno==EWOULDBLOCK)break;else{eof=true;break;}}}
  if(!exited){pid_t w=waitpid(pid,&status,WNOHANG);if(w==pid)exited=true;else if(w<0&&errno!=EINTR){exited=true;status=0;}}
  if(!exited&&chrono::steady_clock::now()>=deadline){timedOut=true;kill(pid,SIGKILL);while(waitpid(pid,&status,0)<0&&errno==EINTR){}exited=true;}
 }
 close(pipefd[0]);if(timedOut){output+="\nexternal process timed out after "+to_string(timeoutSeconds)+" seconds";return 124;}
 return WIFEXITED(status)?WEXITSTATUS(status):128;
}
static string commandText(const vector<string>&args){ostringstream o;for(size_t i=0;i<args.size();++i){if(i)o<<' ';o<<'\'';for(char c:args[i]){if(c=='\'')o<<"'\\''";else o<<c;}o<<'\'';}return o.str();}
static string readOutputFile(const string&path){ifstream in(path,ios::binary);if(!in)throw Diag("IO_ERROR",{path,1,1},"cannot open generated output");ostringstream data;data<<in.rdbuf();if(in.bad())throw Diag("IO_ERROR",{path,1,1},"failed while reading generated output");return data.str();}
static string trim(const string&s){size_t a=s.find_first_not_of(" \t\r");if(a==string::npos)return "";size_t b=s.find_last_not_of(" \t\r");return s.substr(a,b-a+1);}
static string normalizeGNUAssembly(const string&assembly){
 istringstream input(assembly);ostringstream output;string line;size_t lineNo=0;
 while(getline(input,line)){++lineNo;size_t first=line.find_first_not_of(" \t");if(first!=string::npos){size_t directiveEnd=line.find_first_of(" \t",first);string directive=line.substr(first,directiveEnd==string::npos?string::npos:directiveEnd-first);if(directive==".addrsig"||directive==".addrsig_sym"){
   // LLVM MC address-significance metadata is not GNU as syntax and is not
   // required for this ordinary ELF executable pipeline.
   continue;
  }}if(first!=string::npos&&line.compare(first,10,".prefalign")==0){
   string rest=trim(line.substr(first+10));vector<string>parts;size_t at=0;while(true){size_t comma=rest.find(',',at);parts.push_back(trim(rest.substr(at,comma==string::npos?string::npos:comma-at)));if(comma==string::npos)break;at=comma+1;}
   if(parts.size()!=3||parts[0].empty()||parts[1].empty()||(parts[2]!="nop"&&parts[2].empty()))throw Diag("BACKEND_ERROR",{"<llc assembly>",static_cast<int>(lineNo),static_cast<int>(first+1)},"unsupported LLVM .prefalign directive; refusing to emit non-GNU assembly");
   int exponent=-1;try{size_t used=0;exponent=stoi(parts[0],&used);if(used!=parts[0].size()||exponent<0||exponent>30)throw invalid_argument("alignment");}catch(...){throw Diag("BACKEND_ERROR",{"<llc assembly>",static_cast<int>(lineNo),static_cast<int>(first+1)},"invalid LLVM .prefalign alignment exponent");}
   string fill=parts[2];if(fill!="nop"){int byte=-1;try{size_t used=0;byte=stoi(fill,&used);if(used!=fill.size()||byte<0||byte>255)throw invalid_argument("fill");}catch(...){throw Diag("BACKEND_ERROR",{"<llc assembly>",static_cast<int>(lineNo),static_cast<int>(first+1)},"unsupported LLVM .prefalign fill operand");}output<<line.substr(0,first)<<".p2align "<<exponent<<", "<<byte<<"\n";continue;}
   // GNU as has no .prefalign directive. Aligning to the full preferred boundary
   // is a safe, stronger alignment than LLVM's size-dependent preferred alignment.
   output<<line.substr(0,first)<<".p2align "<<exponent<<"\n";continue;
  }
  output<<line<<"\n";
 }
 return output.str();
}
static string tokenDump(vector<Tok>&ts){ostringstream o;for(auto&t:ts)if(t.k!="eof")o<<t.k<<"\t"<<t.s<<"\t"<<t.p.file<<":"<<t.p.line<<":"<<t.p.col<<"\n";return o.str();}
static string symbolsDump(vector<Sym>&s,vector<ResolvedUse>&uses){ostringstream o;o<<"ID\tKIND\tNAME\tSCOPE\tLOCATION\tSIGNATURE\tDEFINED\n";for(auto&x:s){o<<x.id<<"\t"<<x.kind<<"\t"<<x.name<<"\t"<<x.scope<<"\t"<<x.p.file<<":"<<x.p.line<<":"<<x.p.col<<"\t";if(x.kind=="function"){o<<x.ret<<"(";for(size_t i=0;i<x.params.size();i++){if(i)o<<",";o<<x.params[i];}o<<")\t"<<(x.defined?"yes":"no");}else o<<"int\t-";o<<"\n";}o<<"\nRESOLVED USES\nNAME\tSYMBOL_ID\tLOCATION\n";for(auto&u:uses)o<<u.name<<"\t"<<u.symbolId<<"\t"<<u.p.file<<":"<<u.p.line<<":"<<u.p.col<<"\n";return o.str();}
static string irDump(vector<IRFunc>&ir){ostringstream o;for(auto&f:ir){o<<"function "<<f.ret<<" "<<f.name<<"(";for(size_t i=0;i<f.params.size();i++){if(i)o<<", ";o<<"v"<<f.params[i].first;}o<<")\n";for(auto&x:f.code){if(x.op=="label")o<<x.d<<":";else if(x.op=="const")o<<"  "<<x.d<<" = const "<<x.a;else if(x.op=="copy")o<<"  "<<x.d<<" = copy "<<x.a;else if(x.op=="bool")o<<"  "<<x.d<<" = bool "<<x.a;else if(x.op=="unary")o<<"  "<<x.d<<" = "<<x.extra<<" "<<x.a;else if(x.op=="bin")o<<"  "<<x.d<<" = "<<x.a<<" "<<x.extra<<" "<<x.b;else if(x.op=="call"){if(!x.d.empty())o<<"  "<<x.d<<" = ";else o<<"  ";o<<"call "<<x.a<<"(";for(size_t i=0;i<x.args.size();i++){if(i)o<<", ";o<<x.args[i];}o<<")";}else if(x.op=="br")o<<"  goto "<<x.a;else if(x.op=="cbr")o<<"  if "<<x.a<<" != 0 goto "<<x.b<<" else goto "<<x.extra;else if(x.op=="ret")o<<"  return"<<(x.a.empty()?"":" "+x.a);o<<"\n";}o<<"end function\n\n";}return o.str();}
static void usage(){cout<<"cminorcc 1.0\nUsage: cminorcc [--check|--dump-tokens|--dump-ast|--dump-symbols|--dump-ir|--emit-backend-ir] [--backend=llvm] input.cm [-o PATH]\n       cminorcc --capabilities | --version | --help\n";}
int main(int argc,char**argv){
 try{
  string action="compile",backend="llvm",input,out;bool help=false,cap=false,version=false;int actions=0;
  for(int i=1;i<argc;i++){string a=argv[i];if(a=="--help")help=true;else if(a=="--version")version=true;else if(a=="--capabilities")cap=true;else if(a=="--check"){action="check";actions++;}else if(a=="--dump-tokens"){action="tokens";actions++;}else if(a=="--dump-ast"){action="ast";actions++;}else if(a=="--dump-symbols"){action="symbols";actions++;}else if(a=="--dump-ir"){action="ir";actions++;}else if(a=="--emit-backend-ir"){action="backend-ir";actions++;}else if(a.rfind("--backend=",0)==0)backend=a.substr(10);else if(a=="-o"){if(++i>=argc){cerr<<"COMMAND_ERROR: -o requires a path\n";return 2;}out=argv[i];}else if(a.size()&&a[0]=='-'){cerr<<"COMMAND_ERROR: unknown option "<<a<<"\n";return 2;}else if(input.empty())input=a;else{cerr<<"COMMAND_ERROR: exactly one input file is allowed\n";return 2;}}
  if(help){usage();return 0;}if(version){cout<<"cminorcc 1.0 (C++17, handwritten lexer/parser, LLVM backend)\n";return 0;}
  if(cap){string v;int vr=runProc({"llc","--version"},v,5);string ver="unavailable";if(vr==0){istringstream vi(v);getline(vi,ver);}cout<<"Language: C Minor 1.0\nTarget: Linux x86-64, System V AMD64 ABI, ELF\nBackend family: LLVM (student IR lowering implemented)\nBackend executable: "<<(vr==0?"llc":"not found")<<"\nInstalled backend version: "<<ver<<"\nAccepted source: exactly one self-contained .cm or .c file\nTypes: signed 32-bit int; void return; 0..6 int parameters\nFeatures: prototypes/definitions, forward declarations, recursion, locals, nested scopes, if/else, while, for, break, continue, return, arithmetic, comparisons, logical short circuit, assignment\nExcluded: preprocessing, globals, pointers, arrays, structs, strings, chars, floating point, external calls, variadics, ++/--, compound assignment, comma operator\nLimits: 32 KiB, 4000 tokens, 32 functions, 6 parameters, 64 locals/block, 16 block/expression nesting levels, 2048 characters/line\nPreprocessing: disabled; directives and line splicing rejected\nOptional extensions: none\n";return 0;}
  if(actions>1){cerr<<"COMMAND_ERROR: --check and stage actions are mutually exclusive\n";return 2;}if(input.empty()){cerr<<"COMMAND_ERROR: missing input file\n";return 2;}if(backend!="llvm"){cerr<<"COMMAND_ERROR: only --backend=llvm is implemented\n";return 2;}if(fs::path(input).extension()!=".cm"&&fs::path(input).extension()!=".c"){cerr<<"COMMAND_ERROR: input must have .cm or .c extension\n";return 2;}
  string src=readFile(input);Lexer lx(src,input);auto toks=lx.run();if(toks.size()>4001)throw Diag("LIMIT_ERROR",{input,1,1},"maximum 4000 tokens exceeded");if(action=="tokens"){cout<<tokenDump(toks);return 0;}Parser parser(toks);auto funcs=parser.parse();Sem sem(funcs);sem.run();if(action=="ast"){dumpAST(funcs,cout);return 0;}if(action=="symbols"){cout<<symbolsDump(sem.syms,sem.resolvedUses);return 0;}if(action=="check")return 0;
  vector<IRFunc> ir;IRGen gen(sem.syms);for(auto&f:funcs)if(!f.proto)ir.push_back(gen.run(f));if(action=="ir"){cout<<irDump(ir);return 0;}
  map<string,string> returns;for(auto&s:sem.syms)if(s.kind=="function")returns[s.name]=s.ret;Lower lower{sem.syms,returns};ostringstream ll;ll<<"; C Minor compiler generated LLVM IR\ntarget triple = \"x86_64-pc-linux-gnu\"\n";for(auto&f:ir)ll<<lower.generate(f)<<"\n";string backendIR=ll.str();
  if(action=="backend-ir"){if(out.empty())cout<<backendIR;else writeFile(out,backendIR);return 0;}
  fs::path dest=out.empty()?fs::path(input).replace_extension(".s"):fs::path(out);fs::path dir=dest.parent_path();if(dir.empty())dir=".";string stem=dest.filename().string();fs::path tmpLL=dir/(stem+".tmp."+to_string(getpid())+".ll"),tmpS=dir/(stem+".tmp."+to_string(getpid())+".s");
  try{
   writeFile(tmpLL.string(),backendIR);vector<string>cmd={"llc","-O0","-mtriple=x86_64-pc-linux-gnu","-filetype=asm",tmpLL.string(),"-o",tmpS.string()};string err;int rc=runProc(cmd,err,30);
   if(rc!=0)throw Diag("BACKEND_ERROR",{input,1,1},"external tool llc failed; command: "+commandText(cmd)+"; exit status: "+to_string(rc)+(err.empty()?string(""):"; output: "+err));
   string generated=readOutputFile(tmpS.string());string normalized=normalizeGNUAssembly(generated);writeFile(tmpS.string(),normalized);
   std::error_code ec;fs::rename(tmpS,dest,ec);if(ec)throw Diag("IO_ERROR",{dest.string(),1,1},"cannot atomically replace output: "+ec.message());
  }catch(...){std::error_code ignored;fs::remove(tmpLL,ignored);fs::remove(tmpS,ignored);throw;}
  std::error_code ignored;fs::remove(tmpLL,ignored);return 0;
 }catch(const Diag&d){cerr<<d.code<<" error ["<<d.code<<"] "<<d.loc.file<<":"<<d.loc.line<<":"<<d.loc.col<<": "<<d.what()<<"\n";return 1;}catch(const exception&e){cerr<<"COMPILER_ERROR: "<<e.what()<<"\n";return 1;}
}
