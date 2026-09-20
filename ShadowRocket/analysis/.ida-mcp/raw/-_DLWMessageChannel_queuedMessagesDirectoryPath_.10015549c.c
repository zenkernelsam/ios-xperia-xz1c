// -[DLWMessageChannel queuedMessagesDirectoryPath] @ 0x10015549c
id __cdecl -[DLWMessageChannel queuedMessagesDirectoryPath](DLWMessageChannel *self, SEL a2)
{
  NSString *v2; // x20
  NSString *v3; // x19
  __int64 v4; // x0
  __int64 v5; // x1
  id v6; // x20
  void *v7; // x21
  void *v8; // x22

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMessageChannel listenerIdentifier](self, "listenerIdentifier"));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("Shadowrocket_%@.messages.nosync"),
           v2));
  objc_release(v2);
  v6 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v4, v5));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "path"));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "stringByAppendingPathComponent:", v3));
  objc_release(v7);
  objc_release(v6);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v8);
}
