// -[DLWInterfaceManager startMonitorWithQueue:] @ 0x100037428
void __cdecl -[DLWInterfaceManager startMonitorWithQueue:](DLWInterfaceManager *self, SEL a2, id a3)
{
  NSObject *v5; // x19
  OS_nw_path_monitor *v6; // x0
  OS_nw_path_monitor *networkPathMonitor; // x8
  NSObject *v8; // x21
  _QWORD v9[4]; // [xsp+0h] [xbp-50h] BYREF
  id v10; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  v5 = (NSObject *)objc_retain(a3);
  objc_storeStrong((id *)&self->_queue, a3);
  v6 = (OS_nw_path_monitor *)nw_path_monitor_create();
  networkPathMonitor = self->_networkPathMonitor;
  self->_networkPathMonitor = v6;
  objc_release(networkPathMonitor);
  nw_path_monitor_set_queue((nw_path_monitor_t)self->_networkPathMonitor, v5);
  objc_initWeak(&location, self);
  v8 = (NSObject *)self->_networkPathMonitor;
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_100037528;
  v9[3] = &unk_1007192C8;
  objc_copyWeak(&v10, &location);
  nw_path_monitor_set_update_handler(v8, v9);
  nw_path_monitor_start((nw_path_monitor_t)self->_networkPathMonitor);
  objc_destroyWeak(&v10);
  objc_destroyWeak(&location);
  objc_release(v5);
}
