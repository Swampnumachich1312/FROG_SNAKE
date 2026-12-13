#include <M5Core2.h>
#include <Wire.h>
/*[261029-00]_蛙描画モデル変更K.K Start*/
#include "frog_model.h"
/*[261029-00]_蛙描画モデル変更K.K END*/

/*[261103-00]_蛇描画モデル変更K.K Start*/
#include "snake_model.h"
/*[261103-00]_蛇描画モデル変更K.K END*/
#define FROG_WIDTH 20
#define FROG_HEIGHT 20
#define JOY_STICK 0x52
#define GROUND_Y 150
#define SCAFFOLD_NUM 5
/*[261014-00]_小型キーボード操作対応K.K Start*/
#define CARDKB 0x5F
/*[261014-00]_小型キーボード操作対応K.K END*/

/*[261104-01]_落下物泡ランダム式追加K.K Start*/
#define BUBBLE_COUNT 5 //　泡
/*[261104-01]_落下物泡ランダム式追加K.K END*/
/*[261105-00]_油追加K.K Start*/
#define OIL_COUNT 3 // 油
/*[261105-00]_油追加追加K.K END*/
#define WORLD_END_X 1250


// プレイヤー(蛙)の構造体
typedef struct
{
  int num;
  int Frog_X; // 蛙のX座標
  int Frog_Y; // 蛙のY座標
  int speed_x; // x方向の速度
  int speed_y; // y方向の速度
  uint16_t color; // 蛙の色
  int Screen_X; // 相対座標
  int Screen_Y;  // 相対座標
  /*[260721-00]_Jump関数K.K Start*/
  bool FrogJump = false;
  /*[260721-00]_Jump関数K.K END*/
  /*[260914-00]_蛙が泡に触れると遅くなるK.K Start */
  // 泡に接触後蛙のスピードステータス変数追加
  bool isSlowed = false;  // 減速状態フラグ
  int SlowTimer = 0; // 減速時間カウント
  /*[260914-00]_蛙が泡に触れると遅くなるK.K END */
  /*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K Start */
  bool fallGrounded = false; // 落下フラグ
  int prevY;                 // 移動前の蛙のY座標
  /*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K END */	

  /*[261029-01]_蛙の移動方向描画_K.K Start */
  bool Frog_Angle = true;
  /*[261029-01]_蛙の移動方向描画_K.K END */



}FROG;

/*[260814-00]_敵キャラの蛇の実装K.K Start*/
typedef struct
{
  int num;
  int Snake_X;
  int Snake_Y;
  int speed_x; // x方向の速度
  uint16_t color; // 蛇の色
  int Snake_width; // 蛇の幅
  int Snake_height; //　蛇の高さ 
/*[260831-00]_蛇の消去K.K END*/  
  int Snake_Screen_X; // 相対座標
  int Snake_Screen_Y;  // 相対座標
  int prevsnake_Screen_X;
  int prevsnake_Screen_Y;
/*[260831-00]_蛇の消去K.K END*/
/*[261102-02]_蛇の移動方向描画_K.K Start */
  bool Snake_Angle = true;
/*[261102-02]_蛇の移動方向描画_K.K END */

}SNAKE;
/*[260814-00]_敵キャラの蛇の実装K.K END*/

/*[260803-00]_地面の実装K.K Start*/
typedef struct
{
  int Ground_X;
  int Ground_Y;
  int width;
  int height;
  uint16_t color;
}SCAFFOLD;
/*[260803-00]_地面の実装K.K END*/

/*[260809-00]_地面(ブロック)を増やすK.K Start*/
typedef struct
{
  int x; // ブロックのX座標
  int y; // ブロックのY座標
  int Block_width; // ブロックの幅
  int Block_height; // ブロックの高さ
  uint16_t color;
}SCAFFOLD2;
/*[260809-00]_地面(ブロック)を増やすK.K END */

/*[260908-00]_落下物(泡の追加)K.K Start */
typedef struct
{
  int bubble_x; // x座標
  int bubble_y; // y座標
  int bubble_speed_y; // 泡の速度
  int bubble_radius; // 泡の半径
  uint16_t color; // 泡の色
/*[261206-00]_泡の画面座標追加K.K Start*/
  int BubbleScreen_X; // 泡の画面上のX座標
/*[261206-00]_泡の画面座標追加K.K END*/
}BUBBLE;
/*[260908-00]_落下物(泡の追加)K.K END */

/*[260925-00]_ゴール地点実装K.K Start*/
typedef struct
{
  int goal_x;
  int goal_y;
  int goal_width;
  int goal_height;
  uint16_t goal_color;

}GOAL_ARRIVE;
/*[260925-00]_ゴール地点実装K.K END*/

/*[261105-00]_油追加追加K.K Start*/
typedef struct 
{
  int Oil_x;
  int Oil_y; 
  bool taken;

}OilItem;
/*[261105-00]_油追加追加K.K END*/


typedef struct
{
  int water_x;
  int water_y;
  int water_speed_x; // 水攻撃のX方向の速度
  bool water_active; // 水攻撃発射フラグ

}WaterShot;

WaterShot shot = {0,0,0,false};

/*[260923-00]_ゲーム状態の管理を実装K.K Start */
enum GameState
{
  STATE_TITLE,
  STATE_PLAY,
  STATE_CLEAR,
  STATE_GAMEOVER
};

GameState currentState = STATE_PLAY;
/*[260923-00]_ゲーム状態の管理を実装K.K END */

// 関数プロトタイプ宣言
/*[260708-00]_蛙の描画関数化K.K Start*/
void PaintFrog(FROG *f); // 蛙の描画
/*[260708-00]_蛙の描画関数化_K.K END*/

/*[260710-01]_蛙の座標移動の関数化K.K Start*/
void FrogCoord(FROG *f);  // 蛙の座標移動
/*[260710-01]_蛙の座標移動の関数化K.K END*/

/*[260710-02]_蛙のスクロールの関数化K.K Start*/
void ScrollFrog(FROG *f);
/*[260710-02]_蛙のスクロールの関数化K.K END*/

/*[260710-00]_Joystick関数化K.K Start*/
void JoyStickMove(FROG *f); // 蛙の移動化
/*[260710-00]_Joystick関数化K.K END*/

/*[260721-00]_Jump関数K.K Start*/
void JumpFrog(FROG *f);
/*[260721-00]_Jump関数K.K END*/

/*[260803-00]_地面の実装K.K Start*/
void PaintScaffold(SCAFFOLD *s);
/*[260803-00]_地面の実装K.K END*/

/*[260809-00]_地面(ブロック)を増やすK.K Start*/
void PaintFloatingBlock(SCAFFOLD2 *b);
/*[260809-00]_地面(ブロック)を増やすK.K END*/

/*[2608010-00]_蛙とブロックの接触 Start*/
void BlockContact(FROG *f,SCAFFOLD2 *b );
/*[2608010-00]_蛙とブロックの接触 END*/

/*[260814-00]_敵キャラの蛇の実装K.K Start*/
void SnakePaint(SNAKE *n);
/*[260814-00]_敵キャラの蛇の実装K.K END*/
/*[260814-00]_敵キャラの蛇の実装K.K Start*/
void SnakeMove(SNAKE *n);
/*[260814-00]_敵キャラの蛇の実装K.K END*/
/*[260831-00]_蛇の前の位置を消す。座標更新K.K Start*/
void ScrollSnake(SNAKE *n);
/*[260831-00]_蛇の前の位置を消す。座標更新K.K END*/

/*[260901-00]_蛇と衝突するとゲームオーバーK.K Start*/
void FrogSnakeContact(FROG *f,SNAKE *n);
/*[260901-00]_蛇と衝突するとゲームオーバーK.K END*/

/*[260905-00]_ゲームオーバー画面作成K.K Start*/
void GameOver(void);
/*[260905-00]_ゲームオーバー画面作成K.K END*/

/*[260905-01]_横スクロール(カメラワーク処理)K.K Start*/
void CameraWork(FROG * f);
/*[260905-01]_横スクロール(カメラワーク処理)K.K END*/

/*[260908-00]_落下物(泡の追加)K.K Start */
void PaintBubble(BUBBLE *bb);
void FrogBubbleContact(FROG * f, BUBBLE *bb);
void ScrollBubble(BUBBLE *bb);
/*[260908-00]_落下物(泡の追加)K.K END */

/*[260913-00]_落下物(泡の追加)_落下処理K.K Start */
void BubbleMove(BUBBLE * bb);
/*[260913-00]_落下物(泡の追加)_落下処理K.K END */

/*[260924-00]_タイトル画面追加K.K Start */
void Title(void);
/*[260924-00]_タイトル画面追加K.K END */

/*[260925-00]_ゴール地点実装K.K Start*/
void GoalSymbol(GOAL_ARRIVE *gf);
/*[260925-00]_ゴール地点実装K.K END*/

/*[260926-00]_ゴール地点接触判定K.K Start*/
void GoalContact(FROG *f, GOAL_ARRIVE *gf);
/*[260926-00]_ゴール地点接触判定K.K END*/

/*[260927-00]_ゲームクリア画面作成K.K Start*/
/*[261104-00]_ゲームクリア関数K.K Start*/
void GameClearScreen(void);
/*[261104-00]_ゲームクリア関数K.K END*/
/*[260927-00]_ゲームクリア画面作成K.K END*/

/*[261014-00]_小型キーボード操作対応K.K Start*/
char ReadCardKB(); // キーを読み取る関数
/*[261014-00]_小型キーボード操作対応K.K END*/

/*[261014-01]_キーボード専用関数追加K.K Start*/
void KeyboardMove(FROG * f);
/*[261014-01]_キーボード専用関数追加K.K END*/

/*[2601017-00]_蛙とブロック2の接触 Start*/
void FrogContactBlock2(FROG *f,SCAFFOLD *s);
/*[2601017-00]_蛙とブロック2の接触 END*/

/*[261025-01]_リスタート初期化関数_K.K Start*/
void RestartGame(FROG *f, SNAKE *n, BUBBLE *bb);
/*[261025-01]_リスタート初期化関数_K.K END*/

/*[261105-00]_油追加追加K.K Start*/
void UpdateOils(FROG *f) ;
/*[261105-00]_油追加追加K.K END*/

/*[261109-00]_水攻撃の追加化K.K Start*/
void UpdateShot(FROG *f,SNAKE *n);
/*[261109-00]_水攻撃の追加化K.K END*/

bool Overlap(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh);
/*[261110-00]_リスタート時のクエスト初期化K.K Start*/
void ResetQuest(void);
/*[261110-00]_リスタート時のクエスト初期化K.K END*/

/*[261106-00]_油の取得数、蛇の撃退数　水攻撃操作画面表示追加K.K Start*/
void DrawQuestHUD(void);
/*[261106-00]_油の取得数、蛇の撃退数　水攻撃操作画面表示追加K.K END*/


/*[261206-00]_泡のランダム再配置追加K.K Start*/
void RandomBubble(BUBBLE *bb,bool contact);
/*[261206-00]_泡のランダム再配置追加K.K END*/
FROG hero_frog;

/*[260814-00]_敵キャラの蛇の実装K.K Start*/
SNAKE villain_snake;
/*[260814-00]_敵キャラの蛇の実装K.K END*/

/*[260930-00]_地面のパターン配列管理K.K Start*/
///*[260803-00]_地面の実装K.K Start*/
//SCAFFOLD ground_block;
///*[260803-00]_地面の実装K.K END*/
SCAFFOLD ground_block[SCAFFOLD_NUM]; // 地面のパターンを配列で管理
/*[260930-00]_地面のパターン配列管理K.K END*/

/*[260809-00]_地面(ブロック)を増やすK.K Start*/
SCAFFOLD2 floating_block;
/*[260809-00]_地面(ブロック)を増やすK.K END*/

/*[260925-00]_ゴール地点実装K.K Start*/
GOAL_ARRIVE goal_flag;
/*[260925-00]_ゴール地点実装K.K END*/

/*[261105-01]_泡の落下ランダム追加K.K Start*/
BUBBLE rainBubbles[BUBBLE_COUNT];
/*[261105-01]_泡の落下ランダム追加K.K END*/


int CameraX = 0;
// 前の位置を消す
int prev_Screen_X;
int prev_Screen_Y;
/*[260908-00]_落下物(泡の追加)K.K Start */
BUBBLE bubble_fall;
int prev_bubble_screen_x;
int prev_bubble_screen_y;
/*[260908-00]_落下物(泡の追加)K.K END */
/*[261019-00]_画面のちらつき改善＿スプライト描画追加K.K Start*/
TFT_eSprite canvas = TFT_eSprite(&M5.Lcd);
/*[261019-00]_画面のちらつき改善＿スプライト描画追加K.K END*/
/*[261104-01]_油収集・水攻撃・ランダム泡の追加K.K Start*/


/*[261105-00]_油収集の追加K.K Start*/
OilItem oils[OIL_COUNT] = {{315, 130, false}, {635, 130, false}, {1090, 90, false}}; // 油の位置
/*[261105-00]_油の追加K.K END*/

bool snakeDefeated = false;
bool touchHeld = false;
int oilCollected = 0;

/*[261104-01]_油収集・水攻撃・ランダム泡の追加K.K END*/
void setup()
{
  M5.begin();
/*[261104-02]_ランダム生成の初期化K.K Start*/

  randomSeed(micros());
/*[261104-02]_ランダム生成の初期化K.K END*/
  Wire.begin(32,33);
  Serial.begin(115200);
 /*[261019-00]_画面のちらつき改善＿スプライト描画追加K.K Start*/
 canvas.setColorDepth(16); // 描画領域
 canvas.createSprite(320,240); 
 /*[261019-00]_画面のちらつき改善＿スプライト描画追加K.K END*/
  hero_frog.Frog_X = 10;
  hero_frog.Frog_Y = GROUND_Y - FROG_HEIGHT;
  hero_frog.color = GREEN;
  // 動作確認
  hero_frog.speed_x = 2;
  /*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K Start */ 
  hero_frog.fallGrounded = true;
  hero_frog.speed_y = 0;
  /*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K END */ 
/*[260930-00]_地面のパターン配列管理K.K Start*/  
///*[260804-00]_地面の実装K.K Start*/
//  ground_block.Ground_X = 0;
//  ground_block.Ground_Y = GROUND_Y;
//  ground_block.color = BLUE;
//  ground_block.width = 320;
//  ground_block.height = 20;
/*[260804-00]_地面の実装K.K END*/
  ground_block[0].Ground_X = 0;
  ground_block[0].Ground_Y = GROUND_Y;
  ground_block[0].color = BLUE;
//   ground_block[0].width = 200;
  ground_block[0].width = 220;
  ground_block[0].height = 20;

  ground_block[1].Ground_X = 260;
  ground_block[1].Ground_Y = GROUND_Y;
  ground_block[1].color = BLUE;
//   ground_block[1].width = 200;
  ground_block[1].width = 220;
/*[261104-04]_2番目の足場の幅調整K.K END*/
  ground_block[1].height = 20;

  ground_block[2].Ground_X = 520;

  ground_block[2].Ground_Y = GROUND_Y;
  ground_block[2].color = BLUE;
  ground_block[2].width = 300;
  ground_block[2].height = 20;

/*[261104-01]_緑の浮遊足場をジャンプ用に変更K.K Start*/
//   ground_block[3].Ground_X = 760;
//   ground_block[3].Ground_Y = 40;
//   ground_block[3].width = 100;
//   ground_block[3].height = 20;

  ground_block[3].Ground_X = 850;
  ground_block[3].Ground_Y = 130;
  ground_block[3].width = 80;
  ground_block[3].height = 12;
/*[261104-01]_緑の浮遊足場をジャンプ用に変更K.K END*/
  ground_block[3].color = GREEN;

/*[261104-01]_赤い高台の配置変更K.K Start*/
//   // 段差
//   ground_block[4].Ground_X = 1050;
//   ground_block[4].Ground_Y = GROUND_Y -30;
//   ground_block[4].width = 100;
//   ground_block[4].height = 50;
  ground_block[4].Ground_X = 960;
  ground_block[4].Ground_Y = 110;
  ground_block[4].width = 260;
  ground_block[4].height = 20;
/*[261104-01]_赤い高台の配置変更K.K END*/
  ground_block[4].color = RED;


/*[260930-00]_地面のパターン配列管理K.K END*/

/*[260809-00]_地面(ブロック)を増やすK.K Start*/
floating_block.x = 20;
floating_block.y = 40;
floating_block.Block_width = 100;
floating_block.Block_height = 20;
floating_block.color = GREEN;
/*[260809-00]_地面(ブロック)を増やすK.K END*/

/*[260814-00]_敵キャラの蛇の実装K.K Start*/
/*[261102-03]_蛇の初期位置変更K.K Start*/

// villain_snake.Snake_X = 50;

villain_snake.Snake_X = 550;
/*[261102-03]_蛇の初期位置変更K.K END*/
villain_snake.Snake_Y = GROUND_Y - 32;
villain_snake.speed_x = 1;
villain_snake.color = RED;
villain_snake.Snake_width = 32;
villain_snake.Snake_height = 32;
/*[260831-00]_蛇の消去K.K Start*/
// 初期描画位置をセット
villain_snake.prevsnake_Screen_X = villain_snake.Snake_X - CameraX;
villain_snake.prevsnake_Screen_Y = villain_snake.Snake_Y;
/*[260831-00]_蛇の消去K.K Start*/
/*[260814-00]_敵キャラの蛇の実装K.K END*/

/*[260908-00]_落下物(泡の追加)K.K Start */
bubble_fall.bubble_x =100;
bubble_fall.bubble_y = 0;
bubble_fall.bubble_speed_y = 3;
bubble_fall.bubble_radius = 9;
bubble_fall.color = BLUE;
/*[260908-00]_落下物(泡の追加)K.K END */

/*[260925-00]_ゴール地点実装K.K Start*/
/*[261104-10]_ゴール位置とサイズ変更K.K Start*/

// goal_flag.goal_x = 300;
// goal_flag.goal_y = 20;
// goal_flag.goal_width = 50;

goal_flag.goal_x = 1160;
goal_flag.goal_y = 100;
goal_flag.goal_width = 35;
/*[261104-10]_ゴール位置とサイズ変更K.K END*/
goal_flag.goal_height = 50;
goal_flag.goal_color = YELLOW;
/*[260925-00]_ゴール地点実装K.K END*/
/*[261107-00]_初回クエスト状態の初期化K.K Start*/

  // 初回起動時にもランダム泡と油の状態を初期化
  ResetQuest();
/*[261107-00]_初回クエスト状態の初期化K.K END*/



}

void loop()
{
  M5.update();
 // Wire.requestFrom(CARDKB,1);
  //if(Wire.available())
 // {
//    char key = Wire.read();
//
//    if(key != 0)
//    {
//      Serial.printf("KEY: %c\n", key);
//    }
//     delay(50);
// }
/*[260923-00]_ゲーム状態の管理を実装K.K Start */
// ゲーム状態がPLAYの場合
if(currentState == STATE_PLAY)
{
  // ゲーム処理

  FROG *f = &hero_frog;
/*[260804-00]_地面の実装K.K Start*/
  SCAFFOLD *s = &ground_block[0];
/*[260804-00]_地面の実装K.K END*/

/*[260809-00]_地面(ブロック)を増やすK.K Start*/
SCAFFOLD2 *b = &floating_block;
/*[260809-00]_地面(ブロック)を増やすK.K END*/

/*[260814-00]_敵キャラの蛇の実装K.K Start*/
  SNAKE *n = &villain_snake;
/*[260814-00]_敵キャラの蛇の実装K.K END*/

/*[260908-00]_落下物(泡の追加)K.K Start */
BUBBLE *bb = &bubble_fall;
/*[260908-00]_落下物(泡の追加)K.K END */

/*[260925-00]_ゴール地点実装K.K Start*/
GOAL_ARRIVE *gf = &goal_flag;
/*[260925-00]_ゴール地点実装K.K END*/

/*[260710-00]_Joystick関数化K.K Start*/
JoyStickMove(f);

/*[260702-00]_ジョイスティック左右移動_K.K END*/
//KeyboardMove(f);
JumpFrog(f);
/*[260710-01]_蛙の座標移動の関数化K.K Start*/
//  f->Frog_X += f->speed_x;
/*[260710-01]_蛙の座標移動の関数化K.K END*/
/*[260710-01]_蛙の座標移動の関数化K.K Start*/
FrogCoord(f);
/*[260710-01]_蛙の座標移動の関数化K.K END*/
/*[261025-00]_画面外落下ゲームオーバー処理K.K Start*/
// 蛙が画面下に完全に落ちた場合
if(f->Frog_Y > 240)
{
  currentState = STATE_GAMEOVER;
}
/*[261025-00]_画面外落下ゲームオーバー処理K.K END*/


/*[2601017-01]_描画前に画面消去K.K Start*/
// M5.Lcd.fillScreen(BLACK);
canvas.fillSprite(BLACK);
/*[2601017-01]_描画前に画面消去K.K END*/
/*[260905-01]_横スクロール(カメラワーク処理)K.K Start*/
CameraWork(f);
/*[260905-01]_横スクロール(カメラワーク処理)K.K END*/
/*[2608010-00]_蛙とブロックの接触 Start*/
/*[261104-]_旧浮遊ブロックの衝突判定を無効化K.K Start*/

// BlockContact(f,b);

// BlockContact(f,b); // 未使用の旧浮遊ブロックを無効化
/*[261104-]_旧浮遊ブロックの衝突判定を無効化K.K END*/
/*[2608010-00]_蛙とブロックの接触 END*/

/*[260908-00]_落下物(泡の追加)K.K Start */
/*[261104-13]_単一泡からランダム泡への変更K.K Start*/

// BubbleMove(bb);
// FrogBubbleContact(f,bb);
/*[261206-00]_泡の配列処理K.K Start*/
// UpdateRain(f);
for(int i = 0; i < BUBBLE_COUNT; i++)
{
  BUBBLE *bb = &rainBubbles[i];
  BubbleMove(bb);
  ScrollBubble(bb);
  PaintBubble(bb);
  FrogBubbleContact(f,bb);
}
/*[261206-00]_泡の配列処理K.K END*/
/*[260908-00]_落下物(泡の追加)K.K END */
/*[260930-00]_地面のパターン配列管理K.K Start*/
///*[260803-00]_地面の実装K.K Start*/
//PaintScaffold(s);
/*[260803-00]_地面の実装K.K END*/
for(int i = 0; i < SCAFFOLD_NUM; i++)
{
  PaintScaffold(&ground_block[i]);
}
/*[260930-00]_地面のパターン配列管理K.K END*/
f->fallGrounded = false;
for(int i = 0; i <SCAFFOLD_NUM; i++)
{
  FrogContactBlock2(f,&ground_block[i]);
}
/*[260809-00]_地面(ブロック)を増やすK.K Start*/
/*[261104-99]_旧浮遊ブロック描画を無効化(コメント整理　　)K.K Start*/
// PaintFloatingBlock(b);
// ===== 変更後（OIL QUEST V3 ）） =====
// PaintFloatingBlock(b); // 余分なブロックは描画しない
/*[261104-14]_旧浮遊ブロック描画を無効化K.K END*/
/*[260809-00]_地面(ブロック)を増やすK.K END*/
/*[260814-00]_敵キャラの蛇の実装K.K Start*/
/*[261104-15]_蛇撃退後の移動停止K.K Start*/
// SnakeMove(n);

if(!snakeDefeated) SnakeMove(n);
/*[261104-15]_蛇撃退後の移動停止K.K END*/
/*[260831-00]_蛇の消去K.K Start*/
ScrollSnake(n);
/*[260831-00]_蛇の消去K.K END*/
/*[260908-00]_落下物(泡の追加)K.K Start *
/*[260908-00]_落下物(泡の追加)K.K END */
/*[2611000-00]_蛇撃退後の描画停止K.K Start*/

if(!snakeDefeated) SnakePaint(n);
/*[2611000-00]_蛇撃退後の描画停止K.K END*/
/*[260814-00]_敵キャラの蛇の実装K.K END*/
/*[261104-18]_蛇撃退後の接触判定停止K.K Start*/
// FrogSnakeContact(f,n);

if(!snakeDefeated) FrogSnakeContact(f,n);
/*[261104-18]_蛇撃退後の接触判定停止K.K END*/

/*[260710-02]_蛙のスクロールの関数化K.K Start*/
ScrollFrog(f);
/*[260710-02]_蛙のスクロールの関数化K.K END*/

 /*[260708-00]_蛙の描画関数化K.K Start*/
  PaintFrog(f);

/*[261105-00]_油追加追加K.K Start*/
  UpdateOils(f);
/*[261105-00]_油追加追加K.K END*/  

/*[261109-00]_水攻撃の追加化K.K Start*/
  UpdateShot(f,n);
/*[261109-00]_水攻撃の追加化K.K END*/


  GoalSymbol(gf);
  DrawQuestHUD();

/*[260708-00]_蛙の描画関数化_K.K END*/

/*[260926-00]_ゴール地点接触判定K.K Start*/
// ゴール接触
/*[261104-01]_ゲーム中のみゴール判定K.K Start*/
// GoalContact(f, gf);
if(currentState == STATE_PLAY) GoalContact(f, gf);
/*[261104-01]_ゲーム中のみゴール判定K.K END*/
/*[260926-00]_ゴール地点接触判定K.K END*/
  

  /*[261019-00]_画面のちらつき改善＿スプライト描画追加K.K Start*/
  canvas.pushSprite(0, 0); // 描画をまとめて画面に転送
  /*[261019-00]_画面のちらつき改善＿スプライト描画追加K.K END*/
  delay(20);
}
// GAMEOVER中
else if(currentState == STATE_GAMEOVER)
{
  GameOver();
  
}
/*[260924-00]_タイトル画面追加K.K Start */
else if(currentState == STATE_TITLE)
{
  Title();
}

else if(currentState == STATE_CLEAR)
{
  // ゲームクリア画面表示
  GameClearScreen();
}
/*[260924-00]_タイトル画面追加K.K END */
//  FROG *f = &hero_frog;
///*[260804-00]_地面の実装K.K Start*/
//  SCAFFOLD *s = &ground_block;
///*[260804-00]_地面の実装K.K END*/

///*[260809-00]_地面(ブロック)を増やすK.K Start*/
//SCAFFOLD2 *b = &floating_block;
///*[260809-00]_地面(ブロック)を増やすK.K END*/

///*[260814-00]_敵キャラの蛇の実装K.K Start*/
//  SNAKE *n = &villain_snake;
///*[260814-00]_敵キャラの蛇の実装K.K END*/

///*[260908-00]_落下物(泡の追加)K.K Start */
//BUBBLE *bb = &bubble_fall;
///*[260908-00]_落下物(泡の追加)K.K END */

///*[260710-00]_Joystick関数化K.K Start*/
// JoyStickMove(f);
// // uint8_t joystick = 127;
// // uint8_t y_raw = 127;
  
////  Wire.requestFrom(JOY_STICK, 3);
////  if(Wire.available())
////  {
////    joystick = Wire.read();
////    y_raw = Wire.read();
////  }
////  //x_raw = Wire.read();
////  // 左へ倒すなら
////  if(joystick < 100)
////  {
////    f->speed_x = -4;
////  }
////  else if(joystick > 150)
////  {
////    f->speed_x = 4;
////  }
////  else
////  {
////    f->speed_x = 0;
////  }
///*[260702-00]_ジョイスティック左右移動_K.K END*/
//JumpFrog(f);
///*[260710-01]_蛙の座標移動の関数化K.K Start*/
////  f->Frog_X += f->speed_x;
///*[260710-01]_蛙の座標移動の関数化K.K END*/
///*[260710-01]_蛙の座標移動の関数化K.K Start*/
//FrogCoord(f);
///*[260710-01]_蛙の座標移動の関数化K.K END*/
///*[260905-01]_横スクロール(カメラワーク処理)K.K Start*/
//CameraWork(f);
///*[260905-01]_横スクロール(カメラワーク処理)K.K END*/
///*[2608010-00]_蛙とブロックの接触 Start*/
/*[261104-21]_旧コメント内の衝突判定表記更新K.K Start*/
// //BlockContact(f,b);
//// BlockContact(f,b); // 未使用の旧浮遊ブロックを無効化
/*[261104-21]_旧コメント内の衝突判定表記更新K.K END*/
///*[2608010-00]_蛙とブロックの接触 END*/

///*[260908-00]_落下物(泡の追加)K.K Start */
//BubbleMove(bb);
//FrogBubbleContact(f,bb);
///*[260908-00]_落下物(泡の追加)K.K END */
///*[260803-00]_地面の実装K.K Start*/
//PaintScaffold(s);
///*[260803-00]_地面の実装K.K END*/
///*[260809-00]_地面(ブロック)を増やすK.K Start*/
// //PaintFloatingBlock(b);
//// PaintFloatingBlock(b); // 余分なブロックは描画しない*/
///*[260809-00]_地面(ブロック)を増やすK.K END*/
///*[260814-00]_敵キャラの蛇の実装K.K Start*/
//SnakeMove(n);
///*[260831-00]_蛇の消去K.K Start*/
//ScrollSnake(n);
///*[260831-00]_蛇の消去K.K END*/
/*[260908-00]_落下物(泡の追加)K.K Start */
//ScrollBubble(bb);
//PaintBubble(bb);
///*[260908-00]_落下物(泡の追加)K.K END */
//SnakePaint(n);
///*[260814-00]_敵キャラの蛇の実装K.K END*/
//FrogSnakeContact(f,n);

///*[260710-02]_蛙のスクロールの関数化K.K Start*/
//ScrollFrog(f);
///*[260710-02]_蛙のスクロールの関数化K.K END*/

////  f->Screen_X = f->Frog_X - CameraX;
////  f->Screen_Y = f->Frog_Y;
//  //hero_frog.Screen_X = Frog_X -CameraX;
//  //hero_frog.Screen_Y = Frog_Y
//  //M5.Lcd.fillRect(f->Screen_X, f->Screen_Y, FROG_WIDTH, FROG_HEIGHT,f->color);

////  // 前の位置を消す
////  M5.Lcd.fillRect(prev_Screen_X,prev_Screen_Y,FROG_WIDTH,FROG_HEIGHT,BLACK);
////  prev_Screen_X = f->Screen_X;
////  prev_Screen_Y = f->Screen_Y; 

//  /*[260708-00]_蛙の描画関数化K.K Start*/
//  PaintFrog(f);
////  // パーツ：胴体（幅14, 高さ12）
////  // 枠の中央寄りに配置（Xを+3、Yを+6 ずらす）
////  M5.Lcd.fillRect(f->Screen_X + 3, f->Screen_Y + 6, 14, 12, f->color);

////  // パーツ：(前足）（幅2, 高さ4）
////  M5.Lcd.fillRect(f->Screen_X + 1,  f->Screen_Y + 10, 2, 4, f->color); // 左手
////  M5.Lcd.fillRect(f->Screen_X + 17, f->Screen_Y + 10, 2, 4, f->color); // 右手

//  // パーツ足（後ろ足）（幅4, 高さ2）
////  M5.Lcd.fillRect(f->Screen_X + 2,  f->Screen_Y + 18, 4, 2, f->color); // 左足
////  M5.Lcd.fillRect(f->Screen_X + 14, f->Screen_Y + 18, 4, 2, f->color); // 右足

//  // パーツ：白目
//  // fillCircle(中心X, 中心Y, 半径, 色)
////  M5.Lcd.fillCircle(f->Screen_X + 6,  f->Screen_Y + 4, 3, WHITE); // 左の白目
////  M5.Lcd.fillCircle(f->Screen_X + 14, f->Screen_Y + 4, 3, WHITE); // 右の白目

////  // パーツ：黒目
////  M5.Lcd.fillCircle(f->Screen_X + 6,  f->Screen_Y + 4, 1, BLACK); // 左の黒目
////  M5.Lcd.fillCircle(f->Screen_X + 14, f->Screen_Y + 4, 1, BLACK); // 右の黒目
///*[260708-00]_蛙の描画関数化_K.K END*/
  

//  delay(20);
/*[260923-00]_ゲーム状態の管理を実装K.K END */
  
}

/*[261104-01]_油収集・水攻撃・ランダム泡の追加K.K Start*/
bool Overlap(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh)
{
  return ax < bx+bw && ax+aw > bx && ay < by+bh && ay+ah > by;
}

/*[261110-00]_リスタート時のクエスト初期化K.K Start*/
void ResetQuest()
{
  oilCollected = 0; // 油の初期化
  snakeDefeated = false; // 蛇の初期化
  shot.water_active = false; // 水攻撃発射のフラグ初期
  touchHeld = M5.Touch.ispressed(); // 画面タッチ状態の取得
  // 収集→初期未収集へ(oil)
  for(int i = 0;i < OIL_COUNT; i++) oils[i].taken = false;

  //　泡の状態の初期化
  for(int i=0; i < BUBBLE_COUNT; i++)
   {
    //座標のランダム設定
    rainBubbles[i].bubble_x = random(40,WORLD_END_X);
    rainBubbles[i].bubble_y = random(-220,-10);
    // 落下速度をランダム
    rainBubbles[i].bubble_speed_y = random(2,5);
    rainBubbles[i].bubble_radius = 7; //半径
    rainBubbles[i].color = CYAN; // 泡の色
  }
}
/*[261110-00]_リスタート時のクエスト初期化K.K END*/

/*[261109-00]_水攻撃の追加化K.K Start*/
void UpdateShot(FROG *f,SNAKE *n)
 {
  bool touching = M5.Touch.ispressed(); // 画面タッチ状態を取得
  // 画面タッチかつ水攻撃が発射されていない場合
  if(touching && !touchHeld && !shot.water_active) 
  {
    shot.water_active = true; // 水攻撃のフラグたつ
    shot.water_speed_x = f->Frog_Angle ? 9 : -9; // 蛙のむきに応じて水攻撃の方向が変わる 
    shot.water_x = f->Frog_X + (shot.water_speed_x > 0 ? FROG_WIDTH : -8);// 蛙のむきに応じて座標がかわる
    shot.water_y = f->Frog_Y + 9; // y座標設定
  }
  touchHeld = touching; // 現在のタッチ状態保存→次回の判定用に
  // 水攻撃しないなら終了
  if(!shot.water_active)
  {
    return;
  } 
  shot.water_x += shot.water_speed_x; // 水攻撃座標更新
  int sx = shot.water_x - CameraX; // 画面上のx座標計算
  canvas.fillCircle(sx,shot.water_y,5,CYAN); // 描画
  // 水攻撃が画面外、ステージ外にでた場合
  if(sx < -10 || sx > 330 || shot.water_x<0 || shot.water_x > WORLD_END_X+30)
  {
    shot.water_active = false; // 攻撃無効
  }
  // 蛇を倒していないかつ水攻撃が有効　蛇と水がふれた 
  if(!snakeDefeated && shot.water_active && Overlap(shot.water_x-5,shot.water_y-5,10,10,n->Snake_X,n->Snake_Y,n->Snake_width,n->Snake_height)) 
  {
    snakeDefeated = true; // 蛇を撃退
    shot.water_active = false; // 水攻撃初期
  }
}
/*[261109-00]_水攻撃の追加化K.K END*/

/*[261105-00]_油item追加.K Start*/
void UpdateOils(FROG *f) 
{
  for(int i = 0;i < OIL_COUNT; i++)
   {
    // 油が取得済みの場合
    if(oils[i].taken) continue;

    int OilScreen_X = oils[i].Oil_x - CameraX; // oilの画面上のx座標を計算
    //描画
    canvas.fillRect(OilScreen_X,oils[i].Oil_y,12,15,YELLOW);
    canvas.drawRect(OilScreen_X,oils[i].Oil_y,12,15,WHITE);
    // 油との接触判定
    if(Overlap(f->Frog_X,f->Frog_Y,FROG_WIDTH,FROG_HEIGHT,oils[i].Oil_x,oils[i].Oil_y,12,15)) 
    {
      oils[i].taken=true;
      oilCollected++;
    }
  }
}
/*[261105-00]_油item追加K.K END*/

/*[261106-00]_油の取得数、蛇の撃退数　水攻撃操作画面表示追加K.K Start*/
void DrawQuestHUD() 
{
  canvas.setTextColor(WHITE,BLACK);
  canvas.setCursor(6,6);
  canvas.printf("OIL %d/%d  SNAKE:%s",oilCollected,OIL_COUNT,snakeDefeated?"OK":"! ");
  canvas.setCursor(6,20);
  canvas.print("Touch: water shot");
}
/*[261106-00]_油の取得数、蛇の撃退数　水攻撃操作画面表示追加K.K Start*/

/*[260708-00]_蛙の描画関数化K.K Start*/
void PaintFrog(FROG *f) // 蛙の描画
{
 // 20×20の画像を1ピクセルずつ描画
    for (int y = 0; y < FROG_HEIGHT; y++)
    {
        for (int x = 0; x < FROG_WIDTH; x++)
        {
          int imageX = f->Frog_Angle ? x:(FROG_WIDTH - 1 - x);
            // 画像配列から色を取得
            uint16_t color = FROG_MODEL_PIXELS[y * FROG_WIDTH + imageX];

            // マゼンタ色（0xF81F）は描画しない
            if (color != 0xF81F)
            {
                canvas.drawPixel(
                    f->Screen_X + x,
                    f->Screen_Y + y,
                    color
                );
            }
        }
    }

////  // パーツ：胴体（幅14, 高さ12）
//  // 枠の中央寄りに配置（Xを+3、Yを+6 ずらす）
//   M5.Lcd.fillRect(f->Screen_X + 3, f->Screen_Y + 6, 14, 12, f->color);
//  canvas.fillRect(f->Screen_X + 3, f->Screen_Y + 6, 14, 12, f->color);

  // パーツ：(前足）（幅2, 高さ4）
//   M5.Lcd.fillRect(f->Screen_X + 1,  f->Screen_Y + 10, 2, 4, f->color); // 左手
//  canvas.fillRect(f->Screen_X + 1,  f->Screen_Y + 10, 2, 4, f->color); // 左手
//   M5.Lcd.fillRect(f->Screen_X + 17, f->Screen_Y + 10, 2, 4, f->color); // 右手
//  canvas.fillRect(f->Screen_X + 17, f->Screen_Y + 10, 2, 4, f->color); // 右手

  // パーツ足（後ろ足）（幅4, 高さ2）
//   M5.Lcd.fillRect(f->Screen_X + 2,  f->Screen_Y + 18, 4, 2, f->color); // 左足
 // canvas.fillRect(f->Screen_X + 2,  f->Screen_Y + 18, 4, 2, f->color); // 左足
//   M5.Lcd.fillRect(f->Screen_X + 14, f->Screen_Y + 18, 4, 2, f->color); // 右足
 //// canvas.fillRect(f->Screen_X + 14, f->Screen_Y + 18, 4, 2, f->color); // 右足

  // パーツ：白目
  // fillCircle(中心X, 中心Y, 半径, 色)
//   M5.Lcd.fillCircle(f->Screen_X + 6,  f->Screen_Y + 4, 3, WHITE); // 左の白目
//  canvas.fillCircle(f->Screen_X + 6,  f->Screen_Y + 4, 3, WHITE); // 左の白目
//   M5.Lcd.fillCircle(f->Screen_X + 14, f->Screen_Y + 4, 3, WHITE); // 右の白目
 // canvas.fillCircle(f->Screen_X + 14, f->Screen_Y + 4, 3, WHITE); // 右の白目

  // パーツ：黒目
//   M5.Lcd.fillCircle(f->Screen_X + 6,  f->Screen_Y + 4, 1, BLACK); // 左の黒目
//  canvas.fillCircle(f->Screen_X + 6,  f->Screen_Y + 4, 1, BLACK); // 左の黒目
//   M5.Lcd.fillCircle(f->Screen_X + 14, f->Screen_Y + 4, 1, BLACK); // 右の黒目
 // canvas.fillCircle(f->Screen_X + 14, f->Screen_Y + 4, 1, BLACK); // 右の黒目
 /*[261029-00]_蛙描画モデル変更K.K END*/
} 
/*[260708-00]_蛙の描画関数化_K.K END*/

/*[260710-00]_Joystick関数化K.K Start*/
void JoyStickMove(FROG *f)
{
  
  uint8_t joystick = 127;
  uint8_t y_raw = 127;
  
  Wire.requestFrom(JOY_STICK, 3); // ジョイスティックへデータ要求
  // データ受信できたら
  if(Wire.available())
  {
    // x方向の値取得
    joystick = Wire.read();
    // y方向の値取得
    y_raw = Wire.read();
  }
  //x_raw = Wire.read();
  
/*[260914-00]_蛙が泡に触れると遅くなるK.K Start */
int move_speed =  4; // デフォルトの速度
if(f->isSlowed)
{
  move_speed = 2; // 速度を減速する
  // タイマーを減らす
  f->SlowTimer--;
  if(f->SlowTimer < 0)
  {
    f->isSlowed = false; // 通常速度に戻る(時間経過)
  }
  
}
/*[260914-00]_蛙が泡に触れると遅くなるK.K END */
  // 左へ倒すなら
  if(joystick < 100)
  {
/* [260914-01]_固定値4から減速対応変数へ変更K.K Start */
    //f->speed_x = -4;
    f->speed_x = -move_speed;
/* [260914-01]_固定値4から減速対応変数へ変更K.K END */
/*[261029-01]_蛙の移動方向描画_K.K Start */
    f->Frog_Angle = false; // 画像反転蛙の向き
/*[261029-01]_蛙の移動方向描画_K.K END */    
  }
  else if(joystick > 150)
  {
/* [260914-01]_固定値4から減速対応変数へ変更K.K Start */
//    f->speed_x = 4;
    f->speed_x = move_speed;
/* [260914-01]_固定値4から減速対応変数へ変更K.K END */
/*[261029-01]_蛙の移動方向描画_K.K Start */
    f->Frog_Angle = true;
/*[261029-01]_蛙の移動方向描画_K.K END */
  }
  else
  {
    f->speed_x = 0;
  }
  
  // ジャンプ判定
  if( y_raw > 150)
  {
  /*[261101-01]_空中でジャンプできないように改善_K.K Start */
    // 蛙が足場に接している場合
    if(f->fallGrounded == true)  
 //   // ジャンプしてない場合
 //   if(f->FrogJump == false)
   /*[261101-01]_空中でジャンプできないように改善_K.K END */
    {
      // ジャンプ要求
      f->FrogJump = true;
  /*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K Start */
      // 接地状態を解除
      f->fallGrounded = false;
  /*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K END */
      // 初速
      f->speed_y = -8;
    }

  }

}
/*[260710-00]_Joystick関数化K.K END*/

/*[260710-02]_蛙のスクロールの関数化K.K Start*/
void ScrollFrog(FROG *f)
{
  f->Screen_X = f->Frog_X - CameraX; // 画面上のｘ座標計算
  f->Screen_Y = f->Frog_Y;
 // M5.Lcd.fillRect(f->Screen_X, f->Screen_Y, FROG_WIDTH, FROG_HEIGHT,f->color);

  // 前の位置を消す
//   M5.Lcd.fillRect(prev_Screen_X,prev_Screen_Y,FROG_WIDTH,FROG_HEIGHT,BLACK);
  prev_Screen_X = f->Screen_X;
  prev_Screen_Y = f->Screen_Y; 
}
/*[260710-02]_蛙のスクロールの関数化K.K END*/

void FrogCoord(FROG *f)
{
  f->Frog_X += f->speed_x; //speed_xの値だけ蛙のx座標を更新する
}

/*[260721-00]_Jump関数K.K Start*/
void JumpFrog(FROG *f)
{
  // 移動前のY座標を保存
  f->prevY = f->Frog_Y;
  /*[260802-00]_Jump機能実装K.K Start*/
  // ジャンプ中なら
 // if(f->FrogJump == true)
  {
/*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K Start */  
    // 蛙が足場に接していない場合
    if(f->fallGrounded == false)
    {
            // 蛙のy座標を更新
      f->Frog_Y += f->speed_y;
      // 落下する(重力が加算)
      f->speed_y++;
    }
  

  //  // 上昇
  //  f->Frog_Y += f->speed_y;
  //  // 重力
  //  f->speed_y++;

    
  //  // 地面についたら
  //  if(f->Frog_Y + FROG_HEIGHT > GROUND_Y)
  //  {
      // 蛙の足の位置を地面に合わせる
  //    f->Frog_Y = GROUND_Y - FROG_HEIGHT;
  //    // ジャンプ終了
  //    f->FrogJump = false;
  //    // 縦の速度を0にする
  //    f->speed_y = 0;
  //  }
/*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K END */    
  }
  /*[260802-00]_Jump機能実装K.K END*/
}
/*[260721-00]_Jump関数K.K END*/

/*[260803-00]_地面の実装K.K Start*/
void PaintScaffold(SCAFFOLD *s)
{
/*[2601004-00]_地面の配列実装K.K Start*/
int screenX = s->Ground_X - CameraX;
/*[261019-00]_画面のちらつき改善＿スプライト描画追加K.K Start*/
///*[260803-00]_地面の実装K.K Start*/
//  
//   M5.Lcd.fillRect(screenX,s->Ground_Y,s->width,s->height,s->color);
  canvas.fillRect(screenX,s->Ground_Y,s->width,s->height,s->color);
}
/*[260803-00]_地面の実装K.K END*/

/*[260809-00]_地面(ブロック)を増やすK.K Start*/
void PaintFloatingBlock(SCAFFOLD2 *b)
{
//   M5.Lcd.fillRect(b->x, b->y, b->Block_width, b->Block_height, b->color);
  canvas.fillRect(b->x, b->y, b->Block_width, b->Block_height, b->color);
}
/*[260809-00]_地面(ブロック)を増やすK.K END*/

/*[2608010-00]_蛙とブロックの接触 Start*/
void BlockContact(FROG *f,SCAFFOLD2 *b )
{
  // ブロックの上に着地するなら
  if(f->Frog_Y + FROG_HEIGHT == b->y )
  {
    // 蛙とブロックのX軸が重ねっているか
    if(f->Frog_X + FROG_WIDTH > b->x && f->Frog_X < b->x + b->Block_width)
    {
      // 蛙はブロックの上にいる
      f->Frog_Y = b->y - FROG_HEIGHT;
      // 落下が止まる
      f->speed_y = 0;
      // ジャンプが終了する
      f->FrogJump = false;
    }
  }
/*[2608012-00]_左右ブロックの接触ひとまとめ Start*/
    // ブロックの左、右から衝突するなら
    if(f->Frog_X + FROG_WIDTH == b->x || f->Frog_X == b->x + b->Block_width)
    {
      // 蛙とブロックのy軸が重ねているか
      if(f->Frog_Y + FROG_HEIGHT > b->y && f->Frog_Y < b->y + b->Block_height)
      {
        // 蛙の進行が止まる
        f->speed_x = 0;
      }
    }
//  // ブロックの左から衝突するなら
//  if(f->Frog_X + FROG_WIDTH == b->x)
//  {
//    // // 蛙とブロックのy軸が重ねているか
//    if(f->Frog_Y + FROG_HEIGHT > b->y && f->Frog_Y < b->y + b->Block_height)
//    {
//      // 蛙の進行が止まる
//      f->speed_x = 0;
//    }
   
//  }
//  // ブロックの右から衝突するなら
//  else if( f->Frog_X == b->x + b->Block_width)
//  {
//    // 蛙とブロックのy軸が重ねているか
//    if(f->Frog_Y + FROG_HEIGHT > b->y && f->Frog_Y < b->y + b->Block_height)
//    {
//      // 蛙の進行が止まる
//      f->speed_x = 0;
//    }
//  }

}
/*[2608010-00]_蛙とブロックの接触 END*/
/*[2608012-00]_左右ブロックの接触ひとまとめ END*/


/*[2601017-00]_蛙とブロック2の接触 Start*/
void FrogContactBlock2(FROG *f,SCAFFOLD *s)
{
  // 蛙の右端は地面の左端より右にあり、かつ蛙の左端が地面の右端より左にある場合
  if(f->Frog_X + FROG_WIDTH > s->Ground_X && f->Frog_X < s->Ground_X + s->width)
  {

  /*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K Start */
    if(f->speed_y >= 0 && f->prevY + FROG_HEIGHT <= s->Ground_Y && f->Frog_Y + FROG_HEIGHT >= s->Ground_Y  )
    {
      // 蛙のY座標をブロック上面に合わせる
      f->Frog_Y = s->Ground_Y - FROG_HEIGHT;
      // 落下速度を0にする
      f->speed_y = 0;
      // 着地状態をtrue
      f->fallGrounded = true;
      // ジャンプを終了
      f->FrogJump = false;
    }
 //   // 蛙の足が地面の上にある場合
 //   if(f->Frog_Y + FROG_HEIGHT == s->Ground_Y )
 //   {
 //     // 蛙のY座標を地面の上にあわせる
 //     f->Frog_Y = s->Ground_Y - FROG_HEIGHT;

//      // 落下を停止
//      f->speed_y = 0;

//      //ジャンプを終了
//      f->FrogJump = false;
//    }

  }
}
/*[261024-01]_ブロック上端にいなければ落下処理を追加_K.K Start */
/*[2601017-00]_蛙とブロック2の接触 END*/
/*[260814-00]_敵キャラの蛇の実装K.K Start*/
void SnakePaint(SNAKE *n)
{
/*[261102-00]_蛇の描画変更K.K Start*/
  // 32×32の蛇画像
  for(int y= 0; y<SNAKE_SPRITE_HEIGHT; y++)
  {
    for(int x =0; x < SNAKE_SPRITE_WIDTH; x++)
    {
      //uint16_t color = SNAKE_MODEL_PIXELS[y*SNAKE_SPRITE_WIDTH +x];
      int imageX = n->Snake_Angle ? x : (SNAKE_SPRITE_WIDTH - 1 - x);
      uint16_t color = SNAKE_MODEL_PIXELS[y * SNAKE_SPRITE_WIDTH + imageX];
      // 透明色は描画しない
      if(color != 0xF81F)
      {
        canvas.drawPixel(n->Snake_Screen_X + x, n->Snake_Screen_Y + y,color);
      }
    }
  }
  // 胴体
//   M5.Lcd.fillRect(n->Snake_Screen_X + 10,
//                   n->Snake_Screen_Y + 8,
//                   8,
//                   5,
//                   n->color);
 // canvas.fillRect(n->Snake_Screen_X + 10,
//                  n->Snake_Screen_Y + 8,
//                  8,
//                  5,
      //            n->color);

  // 胴体（少し上に曲げる）
//   M5.Lcd.fillRect(n->Snake_Screen_X + 16,
//                   n->Snake_Screen_Y + 5,
//                   8,
//                   5,
//                   n->color);
//  canvas.fillRect(n->Snake_Screen_X + 16,
//                  n->Snake_Screen_Y + 5,
//                  8,
//                  5,
//                  n->color);

  // 胴体（少し下に曲げる）
//   M5.Lcd.fillRect(n->Snake_Screen_X + 22,
//                   n->Snake_Screen_Y + 8,
//                   7,
//                   5,
//                   n->color);
 // canvas.fillRect(n->Snake_Screen_X + 22,
//                  n->Snake_Screen_Y + 8,
//                  7,
 //                 5,
 ////                 n->color);


  // 頭
//   M5.Lcd.fillCircle(n->Snake_Screen_X + 28,
//                     n->Snake_Screen_Y + 8,
//                     7,
//                     n->color);
//  canvas.fillCircle(n->Snake_Screen_X + 28,
//                    n->Snake_Screen_Y + 8,
//                    7,
//                    n->color);


  // 目
//   M5.Lcd.fillCircle(n->Snake_Screen_X + 31,
//                     n->Snake_Screen_Y + 5,
//                     2,
//                     WHITE);
 // canvas.fillCircle(n->Snake_Screen_X + 31,
 //                   n->Snake_Screen_Y + 5,
 //                   2,
 //                   WHITE);

  // 黒目
//   M5.Lcd.fillCircle(n->Snake_Screen_X + 32,
//                     n->Snake_Screen_Y + 5,
//                     1,
//                     BLACK);
 // canvas.fillCircle(n->Snake_Screen_X + 32,
 //                   n->Snake_Screen_Y + 5,
 //                   1,
 //                   BLACK);


  // 長いしっぽ
//   M5.Lcd.fillRect(n->Snake_Screen_X + 5,
//                   n->Snake_Screen_Y + 8,
//                   7,
//                   4,
//                   n->color);
//  canvas.fillRect(n->Snake_Screen_X + 5,
//                  n->Snake_Screen_Y + 8,
//                  7,
//                  4,
//                  n->color);

//   M5.Lcd.fillRect(n->Snake_Screen_X,
//                   n->Snake_Screen_Y + 10,
//                   7,
//                   3,
//                   n->color);
//  canvas.fillRect(n->Snake_Screen_X,
//                  n->Snake_Screen_Y + 10,
//                  7,
//                  3,
//                  n->color);

//   M5.Lcd.fillRect(n->Snake_Screen_X - 5,
//                   n->Snake_Screen_Y + 8,
//                   6,
//                   3,
//                   n->color);
//  canvas.fillRect(n->Snake_Screen_X - 5,
//                  n->Snake_Screen_Y + 8,
 //                 6,
 //                 3,
 //                 n->color);

  // しっぽの先
//   M5.Lcd.fillRect(n->Snake_Screen_X - 9,
//                   n->Snake_Screen_Y + 6,
//                   5,
//                   2,
//                   n->color);
//  canvas.fillRect(n->Snake_Screen_X - 9,
//                  n->Snake_Screen_Y + 6,
//                  5,
//                  2,
 //                 n->color);


  // 舌
//   M5.Lcd.drawLine(n->Snake_Screen_X + 34,
//                   n->Snake_Screen_Y + 8,
//                   n->Snake_Screen_X + 40,
//                   n->Snake_Screen_Y + 8,
//                   RED);
//  canvas.drawLine(n->Snake_Screen_X + 34,
//                  n->Snake_Screen_Y + 8,
//                  n->Snake_Screen_X + 40,
//                  n->Snake_Screen_Y + 8,
//                  RED);

  // 舌の二股
//   M5.Lcd.drawLine(n->Snake_Screen_X + 40,
//                   n->Snake_Screen_Y + 8,
//                   n->Snake_Screen_X + 43,
//                   n->Snake_Screen_Y + 6,
//                   RED);
//  canvas.drawLine(n->Snake_Screen_X + 40,
  //                n->Snake_Screen_Y + 8,
//                  n->Snake_Screen_X + 43,
//                  n->Snake_Screen_Y + 6,
//                  RED);

//   M5.Lcd.drawLine(n->Snake_Screen_X + 40,
//                   n->Snake_Screen_Y + 8,
//                   n->Snake_Screen_X + 43,
//                   n->Snake_Screen_Y + 10,
//                   RED);
//  canvas.drawLine(n->Snake_Screen_X + 40,
//                  n->Snake_Screen_Y + 8,
//                  n->Snake_Screen_X + 43,
//                  n->Snake_Screen_Y + 10,
//                  RED);
/*[261102-00]_蛇の描画変更K.K END*/
}

/*[260814-00]_敵キャラの蛇の実装K.K END*/
/*[260814-00]_敵キャラの蛇の実装K.K END*/

/*[260814-00]_敵キャラの蛇の実装K.K Start*/
void SnakeMove(SNAKE *n)
{
  n->Snake_X += n->speed_x;
/*[261201-00]_蛇の巡回範囲設定K.K Start*/
  if(n->Snake_X < 525 || n->Snake_X > 750) n->speed_x = -n->speed_x;
/*[261201-00]_蛇の巡回範囲設定K.K END*/
/*[261102-02]_蛇の移動方向描画_K.K Start */
  if(n->speed_x > 0)
  {
    n->Snake_Angle = false; // 右向き
  }
  else if(n->speed_x < 0)
  {
    n->Snake_Angle = true; // 左向き
  }  
/*[261102-02]_蛇の移動方向描画_K.K END */ 
}
/*[260814-00]_敵キャラの蛇の実装K.K END*/

/*[260831-00]_蛇の消去K.K Start*/
void ScrollSnake(SNAKE *n)
{
  // 前の位置を消す
//   M5.Lcd.fillRect(n->prevsnake_Screen_X -10,n->prevsnake_Screen_Y, 55, 20, BLACK);
  n->Snake_Screen_X = n->Snake_X - CameraX; // 画面上のｘ座標計算
  n->Snake_Screen_Y = n->Snake_Y;

  n->prevsnake_Screen_X = n->Snake_Screen_X;
  n->prevsnake_Screen_Y = n->Snake_Screen_Y; 
}
/*[260831-00]_蛇の消去K.K END*/

/*[260901-00]_蛇と衝突するとゲームオーバーK.K Start*/
void FrogSnakeContact(FROG *f,SNAKE *n)
{
  // 蛙が蛇とぶつかった場合
  if(f->Frog_X + FROG_WIDTH > n->Snake_X && f->Frog_X < n->Snake_X + n->Snake_width && f->Frog_Y + FROG_HEIGHT > n->Snake_Y && f->Frog_Y < n->Snake_Y + n->Snake_height)
  {
/*[260923-00]_ゲーム状態の管理を実装K.K Start */
    // ゲームオーバー状態へ変更
    currentState = STATE_GAMEOVER; 
//    // ゲームオーバー
//    GameOver();
/*[260923-00]_ゲーム状態の管理を実装K.K END */
  }
}
/*[260901-00]_蛇と衝突するとゲームオーバーK.K END*/
/*[260905-00]_ゲームオーバー画面作成K.K Start*/
void GameOver(void)
{
  // 画面暗転
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.setTextColor(BLUE);
  M5.Lcd.setCursor(80, 100);
  M5.Lcd.print("GAME OVER");
/*[260923-00]_ゲーム状態の管理を実装K.K Start */
//  // GAMEOVER 表示
//  while(1)
//  {
//    delay(100);
//  }
  // Aボタン押した場合
  if(M5.BtnA.wasPressed())
  {
    currentState = STATE_TITLE;
  }

  // 画面タッチした場合
  if(M5.Touch.ispressed())
  {
    currentState = STATE_TITLE;
  }
}
/*[260905-00]_ゲームオーバー画面作成K.K END*/

/*[260905-01]_横スクロール(カメラワーク処理)K.K Start*/
void CameraWork(FROG * f)
{
  // 画面移動変数(中央160超えたらカメラが蛙を追う)
  int zoomfrogcameraX = f->Frog_X -160;
  // 画面の左端に行く場合
  if(zoomfrogcameraX < 0)
  {
    zoomfrogcameraX = 0;
  }
  CameraX = zoomfrogcameraX;
//   M5.Lcd.setCursor(0, 0);
  canvas.setCursor(0, 0);
//   M5.Lcd.printf("Frog:%d Snake:%d",hero_frog.Frog_X,villain_snake.Snake_X);
  canvas.printf("Frog:%d Snake:%d",hero_frog.Frog_X,villain_snake.Snake_X);
}
/*[260905-01]_横スクロール(カメラワーク処理)K.K END*/

/*[260908-00]_落下物(泡の追加)K.K Start */
/*[261206-00]_泡の描画変更K.K Start*/
// void PaintBubble(BUBBLE *bb)
// {
//   int bubble_screen_x = bb->bubble_x -CameraX; // 泡の画面上のX座標
//   int bubble_screen_y = bb->bubble_y; // 泡の画面上のY座標
//   // 画面内に入っているときのみ描画
//   if(bubble_screen_x + bb->bubble_radius > 0 && bubble_screen_x - bb->bubble_radius < 320)
//   {
// //     M5.Lcd.fillCircle(bubble_screen_x, bubble_screen_y, bb->bubble_radius, bb->color);
//     canvas.fillCircle(bubble_screen_x, bubble_screen_y, bb->bubble_radius, bb->color);
//   }
// }
void PaintBubble(BUBBLE *bb)
{
  // 泡のX座標が画面の描画範囲内にある場合
  if(bb->BubbleScreen_X > -15 && bb->BubbleScreen_X < 335)
  {
    // 泡の画面座標、半径、色を指定して円を描画
    canvas.drawCircle(bb->BubbleScreen_X,bb->bubble_y,bb->bubble_radius,bb->color);
  }
}
/*[261206-00]_泡の描画変更K.K END*/
/*[260908-00]_落下物(泡の追加)K.K END */

/*[260908-00]_落下物(泡の追加)K.K Start */
// 蛙と泡の接触
/*[261206-00]_泡の接触判定変更K.K Start*/
// void FrogBubbleContact(FROG * f, BUBBLE *bb)
// {
//   /*[261027-00]_泡とのあたり判定を修正K.K Start */
//   if(f->Frog_X < bb->bubble_x + bb->bubble_radius && f->Frog_X + FROG_WIDTH > bb->bubble_x - bb->bubble_radius &&
//   f->Frog_Y < bb->bubble_y + bb->bubble_radius && f->Frog_Y + FROG_HEIGHT > bb->bubble_y - bb->bubble_radius)
//   //// 蛙と泡がぶつかる場合
//  // if(f->Frog_X + FROG_WIDTH < bb->bubble_x + bb->bubble_radius && f->Frog_X + FROG_WIDTH > bb->bubble_x - bb->bubble_radius 
//  // && f->Frog_Y + FROG_HEIGHT <  bb->bubble_y + bb->bubble_radius && f->Frog_Y + FROG_HEIGHT > bb->bubble_y - bb->bubble_radius)
//   {
// /*[260914-00]_蛙が泡に触れると遅くなるK.K Start */
//     // 蛙のスピードをデバフする
//     f->isSlowed = true;
//     f->SlowTimer = 100; // およそ2秒間 (20ms * 100 = 2000ms)
//
//     // 泡を消して画面上端へ戻す
//     bb->bubble_y = 0;
// /*[260914-00]_蛙が泡に触れると遅くなるK.K END */
//   }
// }
void FrogBubbleContact(FROG *f,BUBBLE *bb)
{
  if(Overlap(f->Frog_X,f->Frog_Y,FROG_WIDTH,FROG_HEIGHT,
             bb->bubble_x - bb->bubble_radius,bb->bubble_y - bb->bubble_radius,
             bb->bubble_radius * 2,bb->bubble_radius * 2))
  {
    f->isSlowed = true;
    f->SlowTimer = 90;
    RandomBubble(bb,true);
  }
}
/*[261206-00]_泡の接触判定変更K.K END*/
/*[260908-00]_落下物(泡の追加)K.K END */

/*[260908-00]_落下物(泡の追加)K.K Start */
/*[261206-00]_泡の画面座標計算変更K.K Start*/
// void ScrollBubble(BUBBLE *bb)
// {
//   // 前の描画位置を黒で塗りつぶして消す
// //   M5.Lcd.fillCircle(prev_bubble_screen_x, prev_bubble_screen_y, bb->bubble_radius, BLACK);
//
//   // カメラ位置に応じた相対画面座標の計算
//   int bubble_screen_x = bb->bubble_x - CameraX;
//   int bubble_screen_y = bb->bubble_y;
//
//   // 現在の画面座標を保持
//   prev_bubble_screen_x = bubble_screen_x;
//   prev_bubble_screen_y = bubble_screen_y;
//
// }
void ScrollBubble(BUBBLE *bb)
{
  bb->BubbleScreen_X = bb->bubble_x - CameraX;
}
/*[261206-00]_泡の画面座標計算変更K.K END*/
/*[260908-00]_落下物(泡の追加)K.K END */

/*[260913-00]_落下物(泡の追加)_落下処理K.K Start */
/*[261206-00]_泡の落下処理変更K.K Start*/
// void BubbleMove(BUBBLE * bb)
// {
//   bb->bubble_y += bb->bubble_speed_y;
//   // 地面に到達したら
//   if(bb->bubble_y > GROUND_Y)
//   {
//     // 画面の上端へリセット
//     bb->bubble_y = 0;
//      // 必要に応じて出現X位置をランダムに変更することも可能
//   }
// }
void BubbleMove(BUBBLE *bb)
{
  bb->bubble_y += bb->bubble_speed_y;
  if(bb->bubble_y > 230)
  {
    RandomBubble(bb,false);
  }
}
/*[261206-00]_泡の落下処理変更K.K END*/
/*[260913-00]_落下物(泡の追加)_落下処理K.K END */

/*[261206-00]_泡のランダム再配置追加K.K Start*/
void RandomBubble(BUBBLE *bb,bool contact)
{
  bb->bubble_x = random(40,WORLD_END_X);
  // 蛙と接触した場合
  if(contact == true)
  {
    bb->bubble_y = random(-180,-20);
  }
  else
  {
    bb->bubble_y = random(-160,-15);
    bb->bubble_speed_y = random(2,5);
  }
}
/*[261206-00]_泡のランダム再配置追加K.K END*/

/*[260924-00]_タイトル画面追加K.K Start */
void Title(void)
{
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.setTextColor(WHITE);
  M5.Lcd.setCursor(80,100);
  M5.Lcd.print("FROG_SNAKE");

  M5.Lcd.setCursor(70,130);
  M5.Lcd.print("PRESS A BUTTON");
  // Aボタンを押した場合
  if(M5.BtnA.wasPressed())
  {
    // プレイに遷移
/*[261103-00]_タイトル遷移時の再初期化K.K Start*/
    RestartGame(&hero_frog, &villain_snake, &bubble_fall);
/*[261103-00]_タイトル遷移時の再初期化K.K END*/
    currentState = STATE_PLAY;

  }

  // 画面タッチした場合
  if(M5.Touch.ispressed())
  {
  
    RestartGame(&hero_frog, &villain_snake, &bubble_fall);
    // ゲーム状態へ遷移
    currentState = STATE_PLAY;


  }

}
/*[260924-00]_タイトル画面追加K.K END */

/*[260925-00]_ゴール地点実装K.K Start*/
void GoalSymbol(GOAL_ARRIVE *gf)
{
  // ゴールシンボルの表示
//   M5.Lcd.fillRect(gf->goal_x, gf->goal_y, gf->goal_width, gf->goal_height, gf->goal_color);
/*[261109-00]_ゴール描画のスクロール対応K.K Start*/

//   canvas.fillRect(gf->goal_x, gf->goal_y, gf->goal_width, gf->goal_height, gf->goal_color);

  canvas.fillRect(gf->goal_x - CameraX, gf->goal_y, gf->goal_width, gf->goal_height, oilCollected==OIL_COUNT ? GREEN : RED);
/*[261109-00]_ゴール描画のスクロール対応K.K END*/
}
/*[260925-00]_ゴール地点実装K.K END*/

/*[260926-00]_ゴール地点接触判定K.K Start*/
void GoalContact(FROG *f, GOAL_ARRIVE *gf)
{
  // ゴールの上に着地するなら
/*[261104-2]_油3個収集をクリア条件に追加K.K Start*/
//   if(f->Frog_Y + FROG_HEIGHT > gf->goal_y && f->Frog_Y < gf->goal_y + gf->goal_height && f->Frog_X + FROG_WIDTH > gf->goal_x && f->Frog_X < gf->goal_x + gf->goal_width  )
  if(oilCollected == OIL_COUNT && f->Frog_Y + FROG_HEIGHT > gf->goal_y && f->Frog_Y < gf->goal_y + gf->goal_height && f->Frog_X + FROG_WIDTH > gf->goal_x && f->Frog_X < gf->goal_x + gf->goal_width  )
/*[261104-2]_油3個収集をクリア条件に追加K.K END*/
  {
    //ゲーム状態をクリアへ遷移
    currentState = STATE_CLEAR;
    // ゴール判定(GameClear判定関数呼び出し)
    // GameClear(); // 仮関数
  }

}
/*[260926-00]_ゴール地点接触判定K.K END*/

/*[261105-01]_旧ゲームクリア画面処理の整理K.K Start*/
// /*[260927-00]_ゲームクリア画面作成K.K Start*/
// void GameClearScren(void)
// {
//   M5.Lcd.fillScreen(BLACK);
//   M5.Lcd.setTextColor(PINK);
//   M5.Lcd.setCursor(90,100);
//   M5.Lcd.print("GAME_CLEAR!! Congraduation.....");
/*[261104-27]_旧ゲームクリア画面処理の整理K.K END*/

/*[261105-01]_旧ゲームクリア画面のボタン処理整理K.K Start*/

//   // ボタンを押した場合
//   if(M5.BtnA.wasPressed())
//   {
//     // タイトルに遷移
//     currentState = STATE_TITLE;
//   }
// }

/*[261105-01]_旧ゲームクリア画面のボタン処理整理K.K END*/

/*[261014-00]_小型キーボード操作対応K.K Start*/
char ReadCardKB()
{
  Wire.requestFrom(CARDKB,1);
  if(Wire.available())
  {
    return Wire.read();

  }
  return 0;
}
/*[261014-00]_小型キーボード操作対応K.K END*/

/*[261014-01]_キーボード専用関数追加K.K Start*/
void KeyboardMove(FROG * f)
{
  char key = ReadCardKB();
  // Aを押下した場合
  if(key == 'a')
  {
    f->speed_x = -4;
  }
  else if(key == 'd')
  {
    f->speed_x = 4;
  }
  else
  {
    f->speed_x = 0;
  }
}
/*[261014-01]_キーボード専用関数追加K.K END*/

/*[261025-01]_リスタート初期化関数_K.K Start*/
void RestartGame(FROG *f, SNAKE *n, BUBBLE *bb)
{
 // 蛙の初期化
    f->Frog_X = 10;
    f->Frog_Y = GROUND_Y - FROG_HEIGHT;
    f->speed_x = 0;
    f->speed_y = 0;
    f->FrogJump = false;
    f->fallGrounded = true;
    f->isSlowed = false;
    f->SlowTimer = 0;

    // 蛇の初期化
/*[261104-01]_リスタート時の蛇位置変更K.K Start*/
//     n->Snake_X = 50;

    n->Snake_X = 550;
/*[261104-29]_リスタート時の蛇位置変更K.K END*/
  /*[261102-01]_リスタート時、蛇の位置の調整_K.K Start*/  
  //  n->Snake_Y = GROUND_Y - 20;
    n->Snake_Y = GROUND_Y - 32;
  /*[261104-01]_リスタート時、蛇の位置の調整_K.K END*/
    n->speed_x = 1;

    // 泡の初期化
    bb->bubble_x = 100;
    bb->bubble_y = 0;
    bb->bubble_speed_y = 3;

    // カメラ初期化
    CameraX = 0;
/*[261110-00]_リスタート時のクエスト初期化K.K Start*/
    ResetQuest();
/*[261110-00]_リスタート時のクエスト初期化K.K END*/
}
/*[261025-01]_リスタート初期化関数_K.K END*/

void GameClearScreen(void)
{
/*[261109-00]_ゲームクリア画面の表示変更K.K Start*/

//       M5.Lcd.fillScreen(GREEN);
//     M5.Lcd.setTextColor(PINK);
//
//     M5.Lcd.setCursor(100, 100);
//     M5.Lcd.print("GAME CLEAR!");
//
//     M5.Lcd.setCursor(80, 130);
//     M5.Lcd.print("PRESS A BUTTON");
//
//     // Aボタンを押した場合
//     if(M5.BtnA.wasPressed())
//     {
//         currentState = STATE_TITLE;
//     }

  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.setTextColor(GREEN);
  M5.Lcd.setCursor(100,90);
  M5.Lcd.print("GAME CLEAR!");
  M5.Lcd.setTextColor(WHITE);
  M5.Lcd.setCursor(90,120);
  M5.Lcd.print("OIL 3/3 GET!");
  M5.Lcd.setCursor(70,150);
  M5.Lcd.print("PRESS A BUTTON");
  if(M5.BtnA.wasPressed()) currentState = STATE_TITLE;
/*[261109-00]_ゲームクリア画面の表示変更K.K END*/
}
