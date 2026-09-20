// -[DLWMessageChannel postMessage:] @ 0x1001553e4
void __cdecl -[DLWMessageChannel postMessage:](DLWMessageChannel *self, SEL a2, id a3)
{
  id v4; // x19

  v4 = objc_retain(a3);
  if ( -[DLWMessageChannel shouldUseProviderMessageForPosting](self, "shouldUseProviderMessageForPosting") )
  {
    -[DLWMessageChannel postProviderMessage:](self, "postProviderMessage:", v4);
  }
  else if ( -[DLWMessageChannel shouldUseQueuedNotificationsForPosting](self, "shouldUseQueuedNotificationsForPosting") )
  {
    -[DLWMessageChannel postQueuedMessage:](self, "postQueuedMessage:", v4);
  }
  objc_release(v4);
}
