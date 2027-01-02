/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "guide_text.h"

/* Button roles are those of the Digital controls this port starts with
   (docs/recomp-controls.md): a pad without pressure-sensitive buttons has a
   strong and a soft button in place of a firm and a light press. */
const RecompGuidePage recomp_guide_pages[] = {
    {"CONTROLS", "CONTROLLER",
        "# In a match\n"
        "*Left stick* or *D-pad*: move and aim\n"
        "*A* strong attack, *X* soft attack\n"
        "*B* strong receive, *Y* soft receive\n"
        "*Right stick*: tell your partner where to play\n"
        "*START*: pause\n"
        "# In the menus\n"
        "*A* or *START* confirms, *B* or *BACK* goes back\n"
        "*X* opens your items on the island\n"
        "# Music\n"
        "*LB* skips to the next song, *RB* replays it\n"
        "To change the buttons: *Controller Settings*"},
    {"CONTROLS", "KEYBOARD",
        "The keyboard plays as the first controller.\n"
        "*Arrow keys*: D-pad\n"
        "*Z* is A, *X* is B\n"
        "*A* is X, *S* is Y\n"
        "*Q* is RB, *W* is LB\n"
        "*E* is LT, *R* is RT\n"
        "*Enter* is START, *Backspace* is BACK\n"
        "*Alt+Enter* switches full screen.\n"
        "The sticks have no keys, so directing your partner takes a controller."},
    {"THE MATCH", "RULES",
        "Two teams of two girls play. You lead one girl, and the computer plays your partner.\n"
        "Every rally scores, and the team that wins it serves next.\n"
        "The first team to *7 points* wins. A close score goes to deuce, but at 9 all the next point decides.\n"
        "The court has no side lines and no end lines.\n"
        "# Pause menu\n"
        "*Continue* goes back to the match, *Calibration* sets how the buttons respond and *Give Up* "
        "concedes the match."},
    {"THE MATCH", "SERVING",
        "Pick your spot with *Up* and *Down*. Press *A* to throw the ball up, then *A* again as it comes "
        "down. Hold a direction to choose where it lands.\n"
        "What you hold during the throw picks the serve:\n"
        "# Nothing: overhand\n"
        "The everyday serve, with easy timing.\n"
        "# Away from the net: underhand\n"
        "Slow, but it always goes over.\n"
        "# Toward the net: jump serve\n"
        "The hardest to time, and the strongest."},
    {"THE MATCH", "RECEIVING AND SETTING",
        "# Receive\n"
        "Get under the serve or the spike and press *Y*.\n"
        "# Set\n"
        "Press a receive button just as your partner touches the ball. *B* sends a long set to the net, "
        "ready to spike. *Y* gives a quick one when she is at the back. *Up* and *Down* aim it.\n"
        "# Two-touch attack\n"
        "Receive with *B* and your partner attacks at once. Press *B* while she receives and the attack "
        "is yours."},
    {"THE MATCH", "SPIKING AND BLOCKING",
        "# Spike\n"
        "Hold a direction and press *A* when the ball is in reach. Waiting for the right moment matters "
        "more than being early.\n"
        "# Feint\n"
        "*X* drops the ball softly, good against a team that has jumped to block.\n"
        "# Back attack\n"
        "A spike from the back of the court covers a wider area.\n"
        "# Block\n"
        "At the net, press *A* as the other team spikes."},
    {"THE MATCH", "YOUR PARTNER",
        "She places herself, but the *right stick* gives her orders:\n"
        "# Toward the net\n"
        "She stays close and tries to block.\n"
        "# Away from the net\n"
        "She stays back to receive.\n"
        "# Click the stick\n"
        "She decides again, from where you stand.\n"
        "A partner who likes you cheers your best plays. On vacation those plays also earn a bonus."},
    {"VACATION", "TWO WEEKS ON THE ISLAND",
        "GO TO ZACK ISLAND is a holiday of 14 days with the girl you choose. There is no goal to reach: "
        "play, shop, make friends and try the Casino.\n"
        "Take an empty vacation marked *New* to begin, or open a saved one and choose *Continue*.\n"
        "To save, choose *Quit the game* at the pool or at the hotel.\n"
        "When a vacation is over, starting again from its save keeps part of what you had."},
    {"VACATION", "MEETING THE OTHERS",
        "On the map, *Left* and *Right* choose a place and *A* goes there. Where someone is waiting, a "
        "menu opens:\n"
        "# Play\n"
        "A match against that pair, for prize money. You need a partner first.\n"
        "# Present\n"
        "Gives her something from your items.\n"
        "# Partner\n"
        "Asks her to team up. She may refuse if she does not like you much. You can ask even when you "
        "already have a partner."},
    {"VACATION", "PRESENTS AND ITEMS",
        "# Presents\n"
        "Only a *wrapped* item can be given, and the shop wraps it when you buy it. Once opened, it "
        "cannot be wrapped again.\n"
        "Every girl has her own taste. What delights one can annoy another.\n"
        "# Your items\n"
        "*X* opens them on the map and in most places. Change swimsuit there, or put on a hat or "
        "sunglasses.\n"
        "# Tan\n"
        "The sun tans your girl. Sunblock prevents it, and tanning oil speeds it up."},
    {"VACATION", "CAMERA",
        "Going somewhere on your own, or resting at the pool, plays a scene with a camera you control:\n"
        "*Left stick*: change the view\n"
        "*Right stick*: move the camera\n"
        "*X* or *RT*: zoom\n"
        "*Y* or *LT*: switch\n"
        "*Click a stick*: set the camera position\n"
        "The scene depends on several things, so come back at another time."},
    {"THE ISLAND", "POOL",
        "The pool is open until the evening.\n"
        "# Take a rest\n"
        "Lets time pass.\n"
        "# Hopping game\n"
        "Cross the pool on the floating pads. *X* and *Y* jump to the next pad, *A* and *B* jump two "
        "pads. The faster you are, the better the prize.\n"
        "# View items\n"
        "A good place to see a new swimsuit.\n"
        "# Quit the game\n"
        "Saves and goes back to the title."},
    {"THE ISLAND", "BEACHES AND JUNGLE",
        "# Niki Beach\n"
        "On the east shore, named after Zack's girlfriend.\n"
        "# Private Beach\n"
        "Zack's own, in the north. Look out for the animals.\n"
        "# Bass Island\n"
        "A tiny island in the southeast that high water can hide.\n"
        "# Jungle\n"
        "In the middle of the island, where the trees keep the sun off."},
    {"THE ISLAND", "SHOPS AND RADIO STATION",
        "# Sports Shop\n"
        "Swimsuits. What is on sale changes every day.\n"
        "# Accessory Shop\n"
        "Hats, sunglasses, shoes and more, near the harbor. There is talk of other, stranger shops...\n"
        "In a shop, *X* tells you whether you have bought an item before.\n"
        "# Radio Station\n"
        "Choose the songs you hear, with one list for the day and one for the night. *A* adds a song."},
    {"THE ISLAND", "HOTEL",
        "Your evenings are spent here.\n"
        "*Go to the Casino*: see the next chapter\n"
        "*Make a gift*: sends a present to her room\n"
        "*Watch video*: plays the videos you own\n"
        "*View items*, *View Collection*: what you carry, and what you put away\n"
        "*Go to bed*: on to the next morning\n"
        "*Quit the game*: saves and goes to the title\n"
        "To put an item away, pick it in your items and choose *Store*. Two of each fit at most.\n"
        "*Leave tomorrow* ends the vacation early, once you have finished the game."},
    {"CASINO", "ROULETTE, SLOTS AND POKER",
        "You play with your vacation money, so know when to stop.\n"
        "# Roulette\n"
        "Other girls may be at the table.\n"
        "# Slot machines\n"
        "Eight of them, each with its own rules and odds.\n"
        "# Poker\n"
        "*Double Up*: after a win, find a card higher than the one shown to raise your winnings.\n"
        "*Joker Game*: after a win with a joker, find the joker among the hidden cards. Fewer tries pay "
        "more."},
    {"CASINO", "BLACKJACK",
        "Get closer to 21 than the dealer, and no higher.\n"
        "*Hit*: take a card\n"
        "*Stand*: keep your hand\n"
        "*Double Down*: double the bet for one last card\n"
        "*Split*: play a pair as two hands, with a second bet\n"
        "*Surrender*: give up and lose half the bet\n"
        "*Insurance*: a side bet of half your stake when the dealer shows an ace\n"
        "*Even Money*: with blackjack against an ace, take a win equal to your bet"},
    {"EXHIBITION", "A SINGLE MATCH",
        "Play at once, outside any vacation, alone or with a second controller.\n"
        "Choose each girl and her swimsuit, then the court. The same girl cannot play twice.\n"
        "The attitude you give the computer's girls sets how well they play.\n"
        "# Online\n"
        "EXHIBITION also offers to *host* a match, *join* a player or *find* an open room. *LOCAL* is "
        "the game on this machine."},
    {"TIPS", "BEFORE YOU GO",
        "# Two buttons are enough\n"
        "Start with *A* to attack and *B* to pass. The rest can wait.\n"
        "# Let the ball come\n"
        "Spike late rather than early. A perfect hit leaves a trail behind the ball.\n"
        "# Remember her taste\n"
        "Notice how she takes each present before you buy the next one.\n"
        "# Keep your partner happy\n"
        "You cannot play on the island without one."},
};

const unsigned recomp_guide_page_count = sizeof recomp_guide_pages / sizeof recomp_guide_pages[0];
