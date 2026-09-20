// +[DLWLogicalRule ruleWithOperator:argument:] @ 0x1001758d4
DLWLogicalRule *__cdecl +[DLWLogicalRule ruleWithOperator:argument:](id a1, SEL a2, id a3, id a4)
{
  id v6; // x19
  void *v7; // x20
  DLWLogicalRule *v8; // x21
  DLWLogicalRule *v9; // x22

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "scanArgumentsWithString:location:", a4, 0));
  if ( objc_msgSend(v7, "count") )
  {
    v8 = -[DLWLogicalRule initWithOperator:arguments:](
           objc_alloc(&OBJC_CLASS___DLWLogicalRule),
           "initWithOperator:arguments:",
           v6,
           v7);
    if ( -[DLWLogicalRule isAvailable](v8, "isAvailable") )
      v9 = objc_retain(v8);
    else
      v9 = 0;
    objc_release(v8);
  }
  else
  {
    v9 = 0;
  }
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v9);
}
