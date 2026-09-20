// -[DLWScriptScheduler count] @ 0x1001c4394
unsigned __int64 __cdecl -[DLWScriptScheduler count](DLWScriptScheduler *self, SEL a2)
{
  NSMutableDictionary *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks"));
  v3 = -[NSMutableDictionary count](v2, "count");
  objc_release(v2);
  return (unsigned __int64)v3;
}
