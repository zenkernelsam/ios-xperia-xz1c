// -[DLWScriptScheduler removeTask:] @ 0x1001c43d0
void __cdecl -[DLWScriptScheduler removeTask:](DLWScriptScheduler *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableDictionary *v5; // x19
  void *v6; // x22
  NSNumber *v7; // x20

  v4 = objc_retain(a3);
  objc_msgSend(v4, "invalidate");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks"));
  v6 = objc_msgSend(v4, "timerId");
  objc_release(v4);
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v6));
  -[NSMutableDictionary removeObjectForKey:](v5, "removeObjectForKey:", v7);
  objc_release(v7);
  objc_release(v5);
}
