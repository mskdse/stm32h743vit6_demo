const fs=require('fs'), path=require('path');
const tmp=process.env.TEMP;
const read=n=>fs.readFileSync(path.join(tmp,n)).toString('latin1');
const write=(n,s)=>fs.writeFileSync(path.join(tmp,n),Buffer.from(s,'latin1'));
function once(s,a,b,label){const i=s.indexOf(a);if(i<0||s.indexOf(a,i+1)>=0)throw Error(label);return s.slice(0,i)+b+s.slice(i+a.length)}

let main=read('msc_main_plain.c');
main=once(main,'#include "USBH_OPTS.h"','#include "USBH_OPTS.h"\r\n#if USBH_APP_ENABLE && USBH_APP_USE_MSC\r\n#include "usbh_msc_app.h"\r\n#endif','main include');
main=once(main,'\tusart1_my_printf("APP_TASK_RUN......\\r\\n");',
  '#if USBH_APP_ENABLE && USBH_APP_USE_MSC\r\n\tif (USBH_MSC_APP_Init() != 0) Error_Handler();\r\n#else\r\n\tusart1_my_printf("APP_TASK_RUN......\\r\\n");\r\n#endif','main init');
main=once(main,'  for(;;)\r\n\t{','  for(;;)\r\n\t{\r\n#if USBH_APP_ENABLE && USBH_APP_USE_MSC\r\n\t\tUSBH_MSC_APP_Process();\r\n\t\tUSBH_MSC_APP_ShellProcess();\r\n#endif','main loop');
write('msc_main_new.c',main);

let ff=read('msc_ffconf_plain.h');
ff=once(ff,'#define FF_VOLUMES\t\t2','#define FF_VOLUMES\t\t3','volumes');
write('msc_ffconf_new.h',ff);

let disk=read('msc_diskio_plain.c');
disk=once(disk,'#include "diskio.h"', '#include "diskio.h"\r\n#include "USBH_OPTS.h"\r\n#if USBH_APP_USE_MSC\r\n#include "usbh_msc_app.h"\r\n#endif','disk include');
disk=once(disk,'#define DEV_SDIO_CARD\t       1','#define DEV_SDIO_CARD\t       1\r\n#define DEV_USB_MSC           2','disk id');
const cases=[
  'case DEV_USB_MSC: return USBH_MSC_APP_DiskStatus();',
  'case DEV_USB_MSC: return USBH_MSC_APP_DiskStatus();',
  'case DEV_USB_MSC: return USBH_MSC_APP_DiskRead(buff, sector, count);',
  'case DEV_USB_MSC: return USBH_MSC_APP_DiskWrite(buff, sector, count);',
  'case DEV_USB_MSC: return USBH_MSC_APP_DiskIoctl(cmd, buff);'
];
let index=0;
disk=disk.replace(/switch \(pdrv\)\s*\{/g,m=>{
  if(index>=cases.length)throw Error('extra disk switch');
  const result=m+'\r\n#if USBH_APP_USE_MSC\r\n\t\t'+cases[index]+'\r\n#endif';
  index++;
  return result;
});
if(index!==5)throw Error('disk switches '+index);
write('msc_diskio_new.c',disk);

let proj=read('msc_project_plain.uvprojx');
proj=once(proj,'.\\ST_USB_LIB\\STM32_USB_Host_Library\\Class\\CH340\\Inc</IncludePath>',
  '.\\ST_USB_LIB\\STM32_USB_Host_Library\\Class\\CH340\\Inc;.\\ST_USB_LIB\\STM32_USB_Host_Library\\Class\\MSC\\Inc</IncludePath>','project path');
function addFile(group,file,source){
  const start=proj.indexOf('<GroupName>'+group+'</GroupName>');if(start<0)throw Error(group);
  const end=proj.indexOf('</Files>',start);if(end<0)throw Error(group+' files');
  const entry='            <File>\n              <FileName>'+file+'</FileName>\n              <FileType>1</FileType>\n              <FilePath>.\\'+source+'</FilePath>\n            </File>\n';
  proj=proj.slice(0,end)+entry+proj.slice(end);
}
for(const file of ['usbh_msc.c','usbh_msc_bot.c','usbh_msc_scsi.c'])addFile('USBH_CLASS',file,'ST_USB_LIB\\STM32_USB_Host_Library\\Class\\MSC\\Src\\'+file);
addFile('USBH_APP','usbh_msc_app.c','ST_USB_LIB\\USBH_APP\\usbh_msc_app.c');
write('msc_project_new.uvprojx',proj);
