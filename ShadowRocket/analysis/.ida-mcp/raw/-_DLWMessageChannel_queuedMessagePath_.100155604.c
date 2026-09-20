// -[DLWMessageChannel queuedMessagePath] @ 0x100155604
id __cdecl -[DLWMessageChannel queuedMessagePath](DLWMessageChannel *self, SEL a2)
{
  id v3; // x20
  void *v4; // x21
  unsigned __int64 v5; // x23
  NSProcessInfo *v6; // x22
  NSString *v7; // x20
  id v8; // x19
  void *v9; // x21

  v3 = objc_retainAutoreleasedReturnValue(+[DLWMessageContext sharedContext](&OBJC_CLASS___DLWMessageContext, "sharedContext"));
  v4 = objc_msgSend(v3, "nextQueuedMessageSequence");
  objc_release(v3);
  v5 = (unsigned __int64)(CFAbsoluteTimeGetCurrent() * 1000000.0);
  v6 = objc_retainAutoreleasedReturnValue(+[NSProcessInfo processInfo](&OBJC_CLASS___NSProcessInfo, "processInfo"));
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%020llu-%010d-%016llu.message"),
           v5,
           -[NSProcessInfo processIdentifier](v6, "processIdentifier"),
           v4));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMessageChannel queuedMessagesDirectoryPath](self, "queuedMessagesDirectoryPath"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "stringByAppendingPathComponent:", v7));
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v9);
}
