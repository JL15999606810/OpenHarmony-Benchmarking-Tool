import router from '@ohos.router';
import hilog from '@ohos.hilog';
import { BusinessError } from '@ohos.base';

@Entry
@Component

struct Index {
  @State title: string = 'OpenHarmony Render Ability Testing';

  build() {
    Column() {
      //标题行
      Row() {
        Text(this.title)
          .fontSize(50)
          .fontWeight(FontWeight.Bold)
      }
      .height('70%')

      //按钮行
      Row() {
        //行内分三个容器列，每列里面放一个按钮
        Column() {
          Button('RefreshRate Test', { type: ButtonType.Capsule, stateEffect: true })
            .borderRadius(10)
            .backgroundColor(0x317aff)
            .width(120)
            .height(60)
            .fontSize('20fp')
            .fontWeight(600)
            .onClick(() => {
              hilog.info(0, "RenderTest", `2D Test button clicked.`)
              router.replaceUrl({ url: 'pages/test_2d' }).then(() => {
                hilog.info(0, "RenderTest", 'Routed to page 2D Test.')
              }).catch((err: BusinessError) => {
                hilog.error(0, "RenderTest", `Failed to route to page 2D Test.Code is ${err.code}, message is ${err.message}`)
              })
            })
        }
        .width('30%')

        Column() {}.width('5%')

        Column() {
          Button('3D Test', { type: ButtonType.Capsule, stateEffect: true })
            .borderRadius(10)
            .backgroundColor(0x317aff)
            .width(120)
            .height(60)
            .fontSize('20fp')
            .fontWeight(600)
            .onClick(() => {
              hilog.info(0, "RenderTest", `3D Test button clicked.`)
              router.replaceUrl({ url: 'pages/test_3d' }).then(() => {
                hilog.info(0, "RenderTest", 'Routed to page 3D Test.')
              }).catch((err: BusinessError) => {
                hilog.error(0, "RenderTest", `Failed to route to page 3D Test.Code is ${err.code}, message is ${err.message}`)
              })
            })
        }
        .width('30%')

        Column() {}.width('5%')

        Column() {
          Button('Results', { type: ButtonType.Capsule, stateEffect: true })
            .borderRadius(10)
            .backgroundColor(0x317aff)
            .width(120)
            .height(60)
            .fontSize('20fp')
            .fontWeight(600)
            .onClick(() => {
              hilog.info(0, "RenderTest", `Results button clicked.`)
              router.pushUrl({ url: 'pages/results' }).then(() => {
                hilog.info(0, "RenderTest", 'Routed to page Results.')
              }).catch((err: BusinessError) => {
                hilog.error(0, "RenderTest", `Failed to route to page Results.Code is ${err.code}, message is ${err.message}`)
              })
            })
        }
        .width('30%')
      }
      .height('30%')
      .justifyContent(FlexAlign.Center)
    }
    .width('100%')
  }
}