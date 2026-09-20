// -[DLWMessageChannel ensureQueuedMessagesDirectory] @ 0x1001555a4
void __cdecl -[DLWMessageChannel ensureQueuedMessagesDirectory](DLWMessageChannel *self, SEL a2)
{
  id v2; // x19
  NSFileManager *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMessageChannel queuedMessagesDirectoryPath](self, "queuedMessagesDirectoryPath"));
  v3 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  -[NSFileManager createDirectoryAtPath:withIntermediateDirectories:attributes:error:](
    v3,
    "createDirectoryAtPath:withIntermediateDirectories:attributes:error:",
    v2,
    1,
    0,
    0);
  objc_release(v3);
  objc_release(v2);
}
