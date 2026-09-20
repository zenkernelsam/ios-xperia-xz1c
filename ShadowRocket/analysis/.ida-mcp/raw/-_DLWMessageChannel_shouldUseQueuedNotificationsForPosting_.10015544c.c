// -[DLWMessageChannel shouldUseQueuedNotificationsForPosting] @ 0x10015544c
bool __cdecl -[DLWMessageChannel shouldUseQueuedNotificationsForPosting](DLWMessageChannel *self, SEL a2)
{
  NSString *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMessageChannel listenerIdentifier](self, "listenerIdentifier"));
  v3 = -[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("ping"));
  objc_release(v2);
  return v3;
}
