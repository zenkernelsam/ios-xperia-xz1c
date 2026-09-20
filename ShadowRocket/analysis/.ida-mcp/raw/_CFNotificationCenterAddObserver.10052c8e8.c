// _CFNotificationCenterAddObserver @ 0x10052c8e8
// attributes: thunk
void __cdecl CFNotificationCenterAddObserver(
        CFNotificationCenterRef center,
        const void *observer,
        CFNotificationCallback callBack,
        CFStringRef name,
        const void *object,
        CFNotificationSuspensionBehavior suspensionBehavior)
{
  _CFNotificationCenterAddObserver(center, observer, callBack, name, object, suspensionBehavior);
}
