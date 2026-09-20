// -[DLWScriptJSCBridge makeNotification] @ 0x10010301c
id __cdecl -[DLWScriptJSCBridge makeNotification](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptNotificationBridge *notification; // x0
  DLWScriptNotificationBridge *v4; // x0
  DLWScriptNotificationBridge *v5; // x8

  notification = self->_notification;
  if ( !notification )
  {
    v4 = (DLWScriptNotificationBridge *)objc_opt_new(&OBJC_CLASS___DLWScriptNotificationBridge, a2);
    v5 = self->_notification;
    self->_notification = v4;
    objc_release(v5);
    notification = self->_notification;
  }
  return objc_autoreleaseReturnValue(objc_retain(notification));
}
