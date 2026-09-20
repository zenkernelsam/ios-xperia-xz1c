// +[NSMutableURLRequest initialize] @ 0x10001e564
void __cdecl +[NSMutableURLRequest initialize](id a1, SEL a2)
{
  objc_method *ClassMethod; // x20
  objc_method *v4; // x0
  bool v5; // zf

  if ( (id)objc_opt_class(&OBJC_CLASS___NSMutableURLRequest) == a1 )
  {
    ClassMethod = class_getClassMethod((Class)a1, "requestWithURL:");
    v4 = class_getClassMethod((Class)a1, "dlw_requestWithURL:");
    if ( ClassMethod )
      v5 = v4 == 0;
    else
      v5 = 1;
    if ( !v5 )
      method_exchangeImplementations(ClassMethod, v4);
  }
}
