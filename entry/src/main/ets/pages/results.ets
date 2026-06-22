import router from '@ohos.router';
import { BusinessError } from '@ohos.base';
import dataPreferences from '@ohos.data.preferences';
import hilog from '@ohos.hilog';
import { getObjKeys } from './getObjKeys';

@Entry
@Component

struct Results {
  private results: [string, [number, number]][] = [];
  private scroller: Scroller = new Scroller();

  private async loadPreferencesData() {
  try {
    const options: dataPreferences.Options = { name: 'results' };
    const preferences = dataPreferences.getPreferencesSync(getContext(), options);

    const allData = preferences.getAllSync();
    const keys = getObjKeys(allData);

    keys.forEach(key => {
      const value = preferences.getSync(key, 'Array<number>');
      const parsedValue = value as [number, number];
      this.results.push([key, parsedValue]);
    }); 

    hilog.info(0, "RenderTest", `Preference Data successfully loaded.`)
  } catch (error) {
    hilog.error(0, "RenderTest", `Preference Data loading failed.`)
  }
}

  aboutToAppear() {
    this.loadPreferencesData()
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
              console.info(`Return Button clicked.`)
              try {
                router.back()
                console.info('Returned to Index.')
              } catch (err) {
                let code = (err as BusinessError).code;
                let message = (err as BusinessError).message;
                console.error(`Failed to return to Index.Code is ${code}, message is ${message}`)
              }
            })
        }
        .width('20%')

        Column() {}.width('10%')

        Column() {
          Text('Test Results')
            .fontWeight(FontWeight.Bold)
            .fontSize(40)
        }
        .width('70%')
      }
      .height('10%')

      Row(){
        Text('TestDate')
          .width('20%')
          .height(60)
          .fontSize(16)
          .textAlign(TextAlign.Center)
          .margin({ top: 5 })

        Text('Mark')
          .width('60%')
          .height(60)
          .fontSize(16)
          .textAlign(TextAlign.Center)
          .margin({ top: 5 })
      }.height('10%')

      //内容行
      Row() {
        Column() {
          Scroll(this.scroller) {
            Flex({ direction: FlexDirection.Column }) {
              ForEach(this.results, (item: [string, [number, number]]) => {
                Row() {
                  // 显示数组中的字符串
                  Text(item[0])
                    .width('20%')
                    .height(60)
                    .fontSize(16)
                    .textAlign(TextAlign.Center)
                    .margin({ top: 5 })

                  // 将第二个数字转换为百分比格式
                  Text((item[1][1] * 1000).toFixed(2))
                    .width('60%')
                    .height(60)
                    .fontSize(16)
                    .textAlign(TextAlign.Center)
                    .margin({ top: 5 })
                }
              }, (item: [string, [number, number]]) => item[0])
            }.margin({ right: 15 })
          }
          .width('90%')
          .scrollBar(BarState.Off)
          .scrollable(ScrollDirection.Vertical)
          ScrollBar({ scroller: this.scroller, direction: ScrollBarDirection.Vertical, state: BarState.Auto })
        }
      }
        .width('100%')
      }
      .height('80%')
    }
}