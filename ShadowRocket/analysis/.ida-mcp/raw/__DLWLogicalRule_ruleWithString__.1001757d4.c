// +[DLWLogicalRule ruleWithString:] @ 0x1001757d4
DLWLogicalRule *__cdecl +[DLWLogicalRule ruleWithString:](id a1, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x0
  DLWLogicalRule *v6; // x22
  char *v7; // x22
  void *v8; // x20
  void *v9; // x21
  DLWLogicalRule *v10; // x23

  v4 = objc_retain(a3);
  v5 = (char *)objc_msgSend(a1, "scanOperatorWithString:", v4);
  if ( v5 == (char *)0x7FFFFFFFFFFFFFFFLL )
  {
    v6 = 0;
  }
  else
  {
    v7 = v5;
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringWithRange:", 0, v5));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "scanArgumentsWithString:location:", v4, v7 + 1));
    if ( objc_msgSend(v9, "count") )
    {
      v10 = -[DLWLogicalRule initWithOperator:arguments:](
              objc_alloc(&OBJC_CLASS___DLWLogicalRule),
              "initWithOperator:arguments:",
              v8,
              v9);
      if ( -[DLWLogicalRule isAvailable](v10, "isAvailable") )
        v6 = objc_retain(v10);
      else
        v6 = 0;
      objc_release(v10);
    }
    else
    {
      v6 = 0;
    }
    objc_release(v9);
    objc_release(v8);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
