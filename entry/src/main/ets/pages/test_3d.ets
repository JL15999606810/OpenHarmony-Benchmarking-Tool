import router from '@ohos.router';
import { BusinessError } from '@ohos.base';
import hilog from '@ohos.hilog';
import render_testing from 'librender_testing.so';
import displaySync from '@ohos.graphics.displaySync';
import dataPreferences from '@ohos.data.preferences';
import promptAction from '@ohos.promptAction';

@Entry
@Component

struct Test_3d {
  private xcomponentId = 'test_3d';
  @State private testing : boolean = false;
  @State private button_text : string = 'Test'
  @State private button_color : number = 0x317aff
  @StorageLink('Results_3d') results : number[] = [];
  private resmgr = getContext().resourceManager;

  @State fps: number = 0;
  private startTime: number = 0;
  private lastTime: number = 0;
  private currentTime: number = 0;
  private periodStartTime: number = 0;
  private phase: number = 1;
  private displaySync: displaySync.DisplaySync = displaySync.create();

  private getSum(){
    return render_testing.getSum();
  }

  private getFps(){
    this.fps = render_testing.getFps();
  }

  private timeUp(){
    render_testing.time_up();
  }

  private async pushResult() {
    const now = new Date().toISOString();
    const result = (this.getSum() / 10) / (this.currentTime - this.startTime) * 60;
    const options: dataPreferences.Options = { name: 'results' };
    const preferences = await dataPreferences.getPreferences(getContext(), options);

    let isExist: boolean = preferences.hasSync(JSON.stringify(now)); 
    if (!isExist) {
      await preferences.put(JSON.stringify(now), [1, result]);
      await preferences.flush();
      hilog.info(0, "RenderTest", `3d Test result flushed.`)
    } else {
      hilog.error(0, "RenderTest", `3d Test result flushing failed. Key existed`)
    }
  }

  private showFps(frameInfo: displaySync.IntervalInfo) {
    this.currentTime = Number(frameInfo.timestamp) / 1000000;

    if (this.startTime === 0) {
      this.startTime = this.currentTime;
      this.lastTime = this.currentTime;
      this.periodStartTime = this.currentTime;
      return;
    }

    if (this.currentTime - this.lastTime >= 1000) {
      this.lastTime = this.currentTime;
      this.getFps();
    }

    if(this.currentTime - this.periodStartTime >= 10000) {
      this.phase += 1;
      if(this.phase > 3) {
        this.Stop_clicked();
        promptAction.showToast({
          message: 'Test End',
        })
        this.pushResult();
        return;
      }
      this.periodStartTime = this.currentTime;
      this.timeUp();
    }
  }

  private Test_clicked(): void {
    this.button_text = 'Stop';
    this.button_color = 0xffff0088;
    this.testing = true;
    hilog.info(0, "RenderTest", `3d Test Button clicked.`);
    try {
      this.displaySync.start();
      hilog.info(0, "RenderTest", '3d Test started.');
      render_testing.start_3d();
    } catch (err) {
      let code = (err as BusinessError).code;
      let message = (err as BusinessError).message;
      hilog.error(0, "RenderTest", `Failed to start 3d Test. Code is ${code}, message is ${message}`);
    }
  }

  private Stop_clicked(): void {
    this.button_text = 'Test';
    this.button_color = 0x317aff;
    this.testing = false;
    this.startTime = 0;
    hilog.info(0, "RenderTest", `3d Stop Button clicked.`);
    this.displaySync.stop();
    this.fps = 0;
    render_testing.stop();
  }

  build() {
    Column() {
      //返回按钮行
      Row() {
        Column() {
          Button('Back', { type: ButtonType.Capsule, stateEffect: true })
            .backgroundColor(0x317aff)
            .fontWeight(600)
            .onClick(() => {
              hilog.info(0, "RenderTest", `Return Button clicked.`)
              if(this.testing == true){
                router.showAlertBeforeBackPage({
                  message: 'Test ongoing. Interrupt the test and return to title?'
                })
                this.Stop_clicked()
              }
              router.replaceUrl({ url: 'pages/Index' }).then(() => {
                hilog.info(0, "RenderTest", 'Routed to Index.')
              }).catch((err: BusinessError) => {
                hilog.error(0, "RenderTest", `Failed to route to Index.Code is ${err.code}, message is ${err.message}`)
              })
              hilog.info(0, "RenderTest", 'Returned to Index.')
            })
        }
        .width('20%')
        .justifyContent(FlexAlign.Center)

        Column() {}.width('10%')

        Column() {
          Text('3d Test')
            .fontWeight(FontWeight.Bold)
            .fontSize(40)
        }
        .width('70%')
        .justifyContent(FlexAlign.Start)
      }
      .height('10%')
      .justifyContent(FlexAlign.Start)

      //渲染行
      Row() {
        Column() {
          XComponent({ id: this.xcomponentId, type: 'surface', libraryname: 'render_testing' })
            .onLoad(() => {
              render_testing.registerMgr(this.resmgr);
              this.displaySync.on('frame', (frameInfo) => this.showFps(frameInfo));
              hilog.info(0, "RenderTest", '3d onLoad. Registering displaySync callback.');
            })
            .width('100%')
            .height('100%')
              //key是ArkUI用于标识渲染组件的标识，id是native侧的。
            .key(this.xcomponentId)
            .onDestroy(() => {
              this.displaySync.off('frame', this.showFps);
              hilog.info(0, "RenderTest", '3d onDestroy. Unregistering displaySync callback.');
            })
            .backgroundColor(Color.White)
        }
        .justifyContent(FlexAlign.SpaceAround)
        .alignItems(HorizontalAlign.Center)
        .height('80%')
        .width('100%')
        .backgroundColor(Color.White)
        .borderRadius(24)
      }
      .height('70%')

      //参数显示行，包含开始按钮和参数设置入口
      Row() {
        Column() {
          Button(this.button_text, { type: ButtonType.Capsule, stateEffect: true })
            .backgroundColor(this.button_color)
            .fontWeight(600)
            .onClick(() => {
              if (this.testing == false) {
                this.Test_clicked()
              } else {
                this.Stop_clicked()
              }
            })
        }
        .width('20%')
        .justifyContent(FlexAlign.Center)

        Column() {}.width('40%')

        Column() {
          Text('Current FPS: ' + this.fps);
        }
        .width('40%')
        .justifyContent(FlexAlign.Center)
      }
      .height('20%')
      .justifyContent(FlexAlign.Start)
    }
  }
}