// -[DLWLogicalRule first] @ 0x100174d48
id __cdecl -[DLWLogicalRule first](DLWLogicalRule *self, SEL a2)
{
  DLWScriptItem *v3; // x20
  DLWScriptItem *v4; // x19
  id v5; // x0
  void *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule script](self, "script"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule script](self, "script"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](v4, "name"));
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem firstObject](v4, "firstObject"));
  }
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
