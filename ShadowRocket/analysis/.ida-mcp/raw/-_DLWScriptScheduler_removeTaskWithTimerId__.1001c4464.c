// -[DLWScriptScheduler removeTaskWithTimerId:] @ 0x1001c4464
void __cdecl -[DLWScriptScheduler removeTaskWithTimerId:](DLWScriptScheduler *self, SEL a2, unsigned __int64 a3)
{
  NSNumber *v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  NSMutableDictionary *v7; // x20

  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v5);
  if ( v6 )
  {
    objc_msgSend(v6, "invalidate");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks"));
    -[NSMutableDictionary removeObjectForKey:](v7, "removeObjectForKey:", v4);
    objc_release(v7);
  }
  objc_release(v6);
  objc_release(v4);
}
