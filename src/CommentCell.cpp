#include <Geode/modify/CommentOptionsPopup.hpp>
#include <Geode/modify/CommentCell.hpp>
#include "TranslateMenu.hpp"
#include "Manager.hpp"
#include "Utils.hpp"

#define MENU_ID "the-menu-with-buttons-that-im-too-lazy-to-move-into-main-menu-sorry"_spr
#define REPLACEMENT_ID "hidden-comment-replacement-label"_spr
#define FAVORITE_USER_HIGHLIGHT "favorite-user-highlight"_spr
#define formattedReason fmt::format("[{}]", reason).c_str()

// CommentOptionsPopup

using namespace geode::prelude;

class $modify(MyCommentCell, CommentCell) {
	static void onModify(auto& self) {
		(void) self.setHookPriority("CommentCell::loadFromComment", -3999); // using -3999 int prio because im doing stuff before AND after a function call and an enum would make it unclear. also -2123456789 prio on top
		(void) self.setHookPriority("CommentCell::onMoreOptions", -3999); // using -3999 int prio because im doing stuff before AND after a function call and an enum would make it unclear. also -2123456789 prio on top
	}
	struct Fields {
		int authorAccountID {};
		std::string authorUsername {};
		std::string originalCommentText {};
		bool isHidden = false;
		int originalLikeCount {};
		~Fields() {};
	};
	void onMoreOptions(CCObject* sender) {
		Manager::getSharedInstance()->currentComment = geode::Ref(this);
		CommentCell::onMoreOptions(sender);
		Manager::getSharedInstance()->currentComment = nullptr;
	}
	void loadFromComment(GJComment* comment) {
		const auto fields = m_fields.self();
		fields->originalCommentText = comment->m_commentString; // store comment text early before other mods edit the member variable
		fields->originalLikeCount = comment->m_likeCount;

		CommentCell::loadFromComment(comment);
		fields->authorAccountID = comment->m_accountID;
		fields->authorUsername = comment->m_userName;

		if (!Utils::modEnabled() || comment->m_commentDeleted || !m_mainLayer) return;

		const auto manager = Manager::getSharedInstance();

		const auto dateLabel = this->getChildByIDRecursive("date-label");
		const auto commentTextLabel = this->getChildByIDRecursive("comment-text-label");
		if (m_comment->m_isSpam || !dateLabel) return;

		if (Utils::getBool("nameInButton")) MyCommentCell::replaceButtonWithName(comment);
		if (Utils::getBool("blendingComments")) MyCommentCell::applyBlendingToComment();

		const bool isLargeComment = this->m_height != 36;
		const bool isOwnComment = utils::string::toLower(comment->m_userName) == Manager::getSharedInstance()->ownUsername;
		const float spriteScale = isLargeComment ? 1.35f : 1.45f;
		const float menuContentWidth = !isLargeComment ? 40.f : 50.f;

		if (Utils::getBool("favoriteUsers") && Utils::contains<int>(manager->favoriteUsers, fields->authorAccountID) && !isOwnComment) {
			MyCommentCell::recolorCellBackground();
			// MyCommentCell::hideButtons(menu);
		} else if (Utils::getBool("ignorePeople") && Utils::contains<int>(manager->ignoredUsers, fields->authorAccountID) && !isOwnComment) {
			MyCommentCell::passiveHidingComment("Comment from someone you ignored");
			// MyCommentCell::hideButtons(menu);
			MyCommentCell::obfuscateUser(isLargeComment);
		} else if (Utils::getBool("personalFilter") && !isOwnComment && string::containsAny(string::toLower(fields->originalCommentText), manager->dislikedWords)) {
			MyCommentCell::passiveHidingComment("Comment contains word(s) you dislike");
			// MyCommentCell::hideButtons(menu, false);
		} else if (Utils::getBool("hideRoleplay") && !isOwnComment) { // roleplay filter (inaccurate?)
			int numAsterisks = 0;
			int numVerbs = 0;
			for (const std::string& word : string::split(string::toLower(fields->originalCommentText), " ")) {
				if (utils::string::startsWith(word, "*")) {
					numAsterisks += 1;
				}

				if (numAsterisks % 2 == 0) continue;

				if (utils::string::endsWith(word, "ing") || utils::string::endsWith(word, "ed") || utils::string::endsWith(word, "s") || utils::string::endsWith(word, "es") || utils::string::endsWith(word, "ly")) {
					numVerbs += 1;
				}

				if (utils::string::endsWith(word, "ing*") || utils::string::endsWith(word, "ed*") || utils::string::endsWith(word, "s*") || utils::string::endsWith(word, "es*") || utils::string::endsWith(word, "ly*")) {
					numVerbs += 1;
					numAsterisks += 1;
				} else if (utils::string::endsWith(word, "*")) {
					numAsterisks += 1;
				}
			}
			if (numAsterisks > 1 && numVerbs > 0) {
				MyCommentCell::passiveHidingComment("Comment contains concerning roleplay");
				// MyCommentCell::hideButtons(menu, false);
			}
		} else if (Utils::getBool("hideLinks") && !isOwnComment) {
			const std::string& lowercasedComment = geode::utils::string::toLower(fields->originalCommentText);
			const bool slash = geode::utils::string::contains(lowercasedComment, "://");
			const bool com = geode::utils::string::contains(lowercasedComment, ".com");
			const bool ru = geode::utils::string::contains(lowercasedComment, ".ru");
			const bool ua = geode::utils::string::contains(lowercasedComment, ".ua");
			const bool cn = geode::utils::string::contains(lowercasedComment, ".cn");
			const bool co = geode::utils::string::contains(lowercasedComment, ".co");
			const bool net = geode::utils::string::contains(lowercasedComment, ".net");
			const bool edu = geode::utils::string::contains(lowercasedComment, ".edu");
			const bool org = geode::utils::string::contains(lowercasedComment, ".org");
			const bool gg = geode::utils::string::contains(lowercasedComment, ".gg");
			if (slash || com || ru || ua || cn || co || net || edu || org || gg) MyCommentCell::passiveHidingComment("Comment contains link");
		}

		MyCommentCell::likeBaitExterminator(comment, isOwnComment);
		if (isLargeComment) MyCommentCell::rescaleLargeCommentVCT();
	}
	void rescaleLargeCommentVCT() {
		if (this->m_height == 36.f || !Utils::modEnabled() || !Utils::getBool("rescaleLargeComments")) return;
		if (Utils::isModLoaded("thesillydoggo.comment_emojis")) {
			if (const auto textAreaToScale = this->getChildByIDRecursive("thesillydoggo.comment_emojis/comment-text-area-label")) {
				textAreaToScale->setScale(textAreaToScale->getScale() * static_cast<float>(Utils::getDouble("largeRescaleFactor")));
			}
		}
		if (Utils::isModLoaded("prevter.comment_emojis")) {
			if (const auto textAreaToScale = this->getChildByIDRecursive("prevter.comment_emojis/comment-text-area-label")) {
				textAreaToScale->setScale(textAreaToScale->getScale() * static_cast<float>(Utils::getDouble("largeRescaleFactor")));
			}
		}
		if (const auto textAreaToScale = this->getChildByIDRecursive("comment-text-area-label")) {
			textAreaToScale->setScale(textAreaToScale->getScale() * static_cast<float>(Utils::getDouble("largeRescaleFactor")));
		}
	}
	void applyBlendingToComment() {
		if (!Utils::modEnabled() || !Utils::getBool("blendingComments")) return;
		if (const auto label = this->getChildByIDRecursive("comment-text-label"); this->m_height == 36) return static_cast<CCLabelBMFont*>(label)->setBlendFunc({GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA});

		const auto commentTextArea = this->getChildByIDRecursive("comment-text-area-label");
		if (!commentTextArea) return;

		const auto multilineBMFont = commentTextArea->getChildByType<MultilineBitmapFont>(0);
		if (!multilineBMFont) return;

		for (CCLabelBMFont* labelChild : CCArrayExt<CCLabelBMFont*>(multilineBMFont->m_lines)) {
			labelChild->setBlendFunc({GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA});
		}
	}
	void replaceButtonWithName(const GJComment* comment) {
		if (!Utils::modEnabled() || !comment->m_hasLevelID || !Utils::getBool("nameInButton")) return;

		const auto levelIDButton = this->querySelector("main-menu > level-id-button");
		if (!levelIDButton) return;

		const auto buttonSprite = levelIDButton->getChildByType<ButtonSprite>(0);
		if (!buttonSprite) return;

		const auto label = buttonSprite->getChildByType<CCLabelBMFont>(0);
		if (!label) return;

		const int levelID = comment->m_levelID;
		const auto glm = GameLevelManager::get();
		if ((levelID < 129 && levelID > 0) || (!glm->hasDownloadedLevel(levelID) && !glm->hasDownloadedList(levelID))) return;

		const auto level = glm->getSavedLevel(levelID);
		const auto list = glm->getSavedLevelList(-1 * levelID);

		if (!level && !list) return;

		CCLabelBMFont* newLabel = CCLabelBMFont::create("FOOBARBAZ", "bigFont.fnt");
		newLabel->setScale(label->getScale());

		if (level) newLabel->setString(level->m_levelName.c_str());
		else if (list) newLabel->setString(list->m_listName.c_str());

		label->setVisible(false);
		label->setOpacity(0);
		newLabel->limitLabelWidth(buttonSprite->getContentWidth() * 0.9f, label->getScale(), 0.01f);
		newLabel->setID("level-or-list-name"_spr);
		buttonSprite->addChild(newLabel);
		newLabel->setPosition(label->getPosition());

		if (!static_cast<std::string>(newLabel->getString()).empty()) return;

		newLabel->setVisible(false);
		newLabel->setOpacity(0);
		newLabel->removeMeAndCleanup();
		label->setVisible(true);
		label->setOpacity(255);
	}
	void passiveHidingComment(const std::string_view reason) {
		if (!Utils::modEnabled() || !m_mainLayer) return;
		if (!m_fields->isHidden) MyCommentCell::hideCommentVCT(reason);
		else if (const auto fakeLabel = this->m_mainLayer->getChildByID(REPLACEMENT_ID)) {
			static_cast<CCLabelBMFont*>(fakeLabel)->setString(formattedReason);
		}
	}
	void hideCommentVCT(const std::string_view reason = "Comment was hidden manually") {
		if (!Utils::modEnabled() || !m_mainLayer) return;

		if (Utils::getBool("trulyHideIgnored") && reason == "Comment from someone you ignored") {
			this->setUserObject("truly-ignored-comment"_spr, CCBool::create(true));
			this->setUserFlag("truly-ignored-comment"_spr, true);
			this->setPositionX(-65536);
			this->setPositionY(-65536);
			m_fields->isHidden = true;
			this->setZOrder(-65536);
			this->setVisible(false);
			this->setScale(.0f);
			return;
		}

		const bool isHiddenBefore = m_fields->isHidden;
		m_fields->isHidden = !m_fields->isHidden;

		const auto replacement = this->m_mainLayer->getChildByID(REPLACEMENT_ID);
		if (replacement) {
			static_cast<CCLabelBMFont*>(replacement)->setString(formattedReason);
			replacement->setVisible(m_fields->isHidden);
		}

		for (CCNode* childNode : this->m_mainLayer->getChildrenExt<CCNode>()) {
			if (!typeinfo_cast<EmoteSprite*>(childNode)) continue;
			childNode->setVisible(!m_fields->isHidden);
		}

		CCLabelBMFont* fakeLabel = !replacement ? CCLabelBMFont::create(formattedReason, "chatFont.fnt") : nullptr;
		if (fakeLabel) {
			fakeLabel->setID(REPLACEMENT_ID);
			if (Utils::getBool("blendingComments")) fakeLabel->setBlendFunc({GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA});
			this->m_mainLayer->addChild(fakeLabel);
		}

		if (const auto highlight = this->m_mainLayer->getChildByID(FAVORITE_USER_HIGHLIGHT)) {
			highlight->setVisible(isHiddenBefore);
		}

		if (this->m_height == 36) {
			const auto label = static_cast<CCLabelBMFont*>(this->getChildByIDRecursive("comment-text-label"));
			const auto doggoNode = this->getChildByIDRecursive("thesillydoggo.comment_emojis/comment-text-label");
			if (doggoNode) {
				doggoNode->setVisible(isHiddenBefore);
			}
			const auto prevterNode = this->getChildByIDRecursive("prevter.comment_emojis/comment-text-label");
			if (prevterNode) {
				prevterNode->setVisible(isHiddenBefore);
			}
			if (!doggoNode && !prevterNode) {
				label->setVisible(isHiddenBefore);
			}

			if (!fakeLabel) return;
			fakeLabel->setColor(label->getColor());
			fakeLabel->setPosition(label->getPosition());
			fakeLabel->setAnchorPoint(label->getAnchorPoint());
			return fakeLabel->setScale(.7f);
		}

		const auto commentTextArea = this->getChildByIDRecursive("comment-text-area-label");
		if (!commentTextArea) return;

		const auto doggoNode = this->getChildByIDRecursive("thesillydoggo.comment_emojis/comment-text-area-label");
		if (doggoNode) {
			doggoNode->setVisible(isHiddenBefore);
		}
		const auto prevterNode = this->getChildByIDRecursive("prevter.comment_emojis/comment-text-area-label");
		if (prevterNode) {
			prevterNode->setVisible(isHiddenBefore);
		}
		if (!doggoNode && !prevterNode) {
			commentTextArea->setVisible(isHiddenBefore);
		}

		if (!fakeLabel) return;

		const auto mlbmf = commentTextArea->getChildByType<MultilineBitmapFont>(0);
		if (!mlbmf) return;

		const auto cclbmf = mlbmf->getChildByType<CCLabelBMFont>(0);
		if (!cclbmf) return;

		if (const auto firstChar = cclbmf->getChildByType<CCSprite>(0)) fakeLabel->setColor(firstChar->getColor());

		fakeLabel->setPosition(commentTextArea->getPosition());
		return fakeLabel->setAnchorPoint({0.f, 1.f});
	}
	void recolorCellBackground() {
		if (!Utils::modEnabled() || !Utils::getBool("favoriteUsers") || !this->m_mainLayer || this->m_mainLayer->getChildByID(FAVORITE_USER_HIGHLIGHT) || Manager::getSharedInstance()->doNotHighlight || m_accountComment) return;
		if (Utils::getBool("gradientHighlight")) {
			const bool isLargeComment = this->m_height != 36;
			CCSprite* gradientHighlight = isLargeComment ? CCSprite::createWithSpriteFrameName("largeHighlight.png"_spr) : CCSprite::createWithSpriteFrameName("tinyHighlight.png"_spr);
			auto [r, g, b, a] = Utils::getColorAlpha("favoriteUserColor");
			gradientHighlight->setColor({r, g, b});
			gradientHighlight->setOpacity(a);
			gradientHighlight->setAnchorPoint({0, 0});
			gradientHighlight->setBlendFunc({GL_ONE, GL_ONE_MINUS_CONSTANT_ALPHA});
			gradientHighlight->setScale(1.675f);
			gradientHighlight->setID(FAVORITE_USER_HIGHLIGHT);
			this->m_mainLayer->addChild(gradientHighlight);
			gradientHighlight->setZOrder(-10);
			return gradientHighlight->setVisible(!m_fields->isHidden);
		}
		CCLayerColor* highlight = CCLayerColor::create(Utils::getColorAlpha("favoriteUserColor"));
		highlight->setContentSize({340, this->m_height});
		highlight->setID(FAVORITE_USER_HIGHLIGHT);
		this->m_mainLayer->addChild(highlight);
		highlight->setZOrder(-10);
		return highlight->setVisible(!m_fields->isHidden);
	}
	void likeBaitExterminator(GJComment* comment, const bool isOwnComment) {
		const auto fields = m_fields.self();
		if (!Utils::isModLoaded("raydeeux.likebaitexterminator")) return;
		const auto lbe = Utils::getMod("raydeeux.likebaitexterminator");
		if (!lbe->getSettingValue<bool>("enabled")) return;
		comment->m_likeCount = fields->originalLikeCount;
		if (!isOwnComment || comment->m_commentString != lbe->getSettingValue<std::string>("replacementText")) return;
		comment->m_commentString = fields->originalCommentText;
		MyCommentCell::passiveHidingComment("Comment is probably(?) likebait");
	}
	void obfuscateUser(const bool isLargeComment) {
		CCNode* usernameButton = this->getChildByIDRecursive("username-button");
		if (!usernameButton || !m_mainLayer || !Utils::getBool("obfuscateIgnored") || !Utils::modEnabled() || Manager::getSharedInstance()->doNotHighlight || m_accountComment) return;

		const auto fields = m_fields.self();

		auto* usernameLabel = usernameButton->getChildByType<CCLabelBMFont>(0);
		const float originalWidth = usernameLabel->getContentWidth();
		const float originalScale = usernameLabel->getScale();

		for (CCNode* usernameMenu = usernameButton->getParent(); CCNode* node : CCArrayExt<CCNode*>(usernameMenu->getChildren())) node->setVisible(false);
		usernameButton->setVisible(true); // since it was set invisible from the previous forloop

		const std::string& ssn = utils::numToString(fields->authorAccountID);
		const std::string& lastFourSSN = ssn.length() > 4 ? ssn.substr(ssn.length() - 4) : ssn;
		usernameLabel->setString(fmt::format("IgnoredUser{}", lastFourSSN).c_str());
		usernameLabel->limitLabelWidth(originalWidth, originalScale, .001f);
		usernameLabel->setAlignment(kCCTextAlignmentLeft);
		usernameLabel->setAnchorPoint({0.f, .5f});
		usernameLabel->setPositionX(isLargeComment ? -30.f : -24.f);

		if (CCNode* playerIcon = m_mainLayer->getChildByIDRecursive("player-icon")) playerIcon->setVisible(false);
		if (CCNode* percent = m_mainLayer->getChildByIDRecursive("percentage-label")) percent->setVisible(false);
	}
};

class $modify(MyCommentOptionsPopup, CommentOptionsPopup) {
	static void onModify(auto& self) {
		(void) self.setHookPriority("CommentOptionsPopup::init", -3999); // using -3999 int prio because im doing stuff before AND after a function call and an enum would make it unclear. also -2123456789 prio on top
	}
	struct Fields {
		geode::Ref<CommentCell> m_commentCell;
	};
	void onVCTTrans(CCObject*) {
		if (!Utils::modEnabled() || !Utils::getBool("translateComments")) return;
		const auto fields = modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data())->m_fields.self();
		TranslateMenu* translateMenu = TranslateMenu::create(fields->originalCommentText);
		if (!Utils::isModLoaded("timestepyt.deltarune_textboxes") && !CCKeyboardDispatcher::get()->getShiftKeyPressed()) {
			return translateMenu->show();
		}
		TranslateMenu::encodeToURL(fields->originalCommentText);
		const std::string& preferred = Utils::getString("preferredTranslator");
		if (preferred == "Google") return translateMenu->onBoogleTranslate(nullptr);
		if (preferred == "DeepL") return translateMenu->onDeepLTranslate(nullptr);
		if (preferred == "LibreTranslate") return translateMenu->onLibreTranslate(nullptr);
	}
	void onVCTCopy(CCObject*) {
		if (!Utils::modEnabled() || !Utils::getBool("copyCommentText")) return;
		geode::utils::clipboard::write(modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data())->m_fields->originalCommentText);
		Notification::create("Comment text copied!")->show();
	}
	void onVCTHide(CCObject*) {
		if (!Utils::modEnabled() || !Utils::getBool("toggleCommentVisibility") || !m_mainLayer) return;
		modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data())->hideCommentVCT();
		MyCommentOptionsPopup::passiveHidingComment("Comment was hidden manually", false);
	}
	void onVCTIgnore(CCObject*) {
		if (!Utils::modEnabled() || !Utils::getBool("ignorePeople") || !m_mainLayer) return;
		const auto comment = modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data());
		const auto fields = comment->m_fields.self();
		const int accID = fields->authorAccountID;
		if (fields->authorUsername == Manager::getSharedInstance()->ownUsername) return Notification::create("You can't ignore yourself!")->show();
		if (accID == 71) return Notification::create("Nice try, but you can't ignore RobTop!")->show();
		if (accID < 1) return Notification::create("Oof! That's an unregistered user.")->show();
		if (!Utils::addIgnoredUser(accID, fields->authorUsername)) return;
		if (fields->isHidden) MyCommentOptionsPopup::passiveHidingComment("Comment was hidden manually");
		MyCommentOptionsPopup::passiveHidingComment("Comment from someone you ignored");
		MyCommentOptionsPopup::passiveHidingComment("Comment from someone you ignored", false);
		MyCommentOptionsPopup::hideButtons(this->m_mainLayer->getChildByID(MENU_ID));
		MyCommentOptionsPopup::obfuscateUser();
		Notification::create(fmt::format("{} was ignored!", fields->authorUsername))->show();
	}
	void onVCTFavorite(CCObject*) {
		if (!Utils::modEnabled() || !Utils::getBool("favoriteUsers") || !m_mainLayer) return;
		const auto comment = modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data());
		const auto fields = comment->m_fields.self();
		const int accID = fields->authorAccountID;
		if (fields->authorUsername == Manager::getSharedInstance()->ownUsername) return Notification::create("You can't favorite yourself!")->show();
		if (accID < 1) return Notification::create("Oof! That's an unregistered user.")->show();
		if (!Utils::addFavoriteUser(accID, fields->authorUsername)) return;
		comment->recolorCellBackground();
		this->recolorCellBackground();
		MyCommentOptionsPopup::hideButtons(this->m_mainLayer->getChildByID(MENU_ID));
		Notification::create(fmt::format("{} is now a favorite user!", fields->authorUsername))->show();
	}
	void addTheHumanHumanReadableTimestamp() const {
		if (!this->m_comment || !this->m_mainLayer->getChildByID("date-label") || !this->m_mainLayer->getChildByType<CCLabelBMFont>(1) || (!this->m_mainLayer->getChildByID("date-label") != !this->m_mainLayer->getChildByType<CCLabelBMFont>(1))) return;

		auto dateLabel = typeinfo_cast<CCLabelBMFont*>(this->m_mainLayer->getChildByID("date-label"));
		if (!dateLabel) return;

		#ifndef GEODE_IS_WINDOWS
		auto humanReadableDateLabel = CCLabelBMFont::create(fmt::format("({:%A, %B %d, %Y %I:%M:%S %p UTC%Ez})", asp::localtime(asp::time::SystemTime::fromUnix(this->m_comment->m_uploadDateUnix).to_time_t())).c_str(), "chatFont.fnt");
		#else
		auto humanReadableDateLabel = CCLabelBMFont::create(fmt::format("({:%A, %B %d, %Y %I:%M:%S %p (local time)})", asp::localtime(asp::time::SystemTime::fromUnix(this->m_comment->m_uploadDateUnix).to_time_t())).c_str(), "chatFont.fnt");
		#endif
		humanReadableDateLabel->setID("truly-human-readable-unix-timestamp"_spr);
		this->m_mainLayer->addChild(humanReadableDateLabel);

		humanReadableDateLabel->setColor(dateLabel->getColor());
		humanReadableDateLabel->setOpacity(dateLabel->getOpacity());
		humanReadableDateLabel->setScale(dateLabel->getScale() * .8f);
		humanReadableDateLabel->setPosition(dateLabel->getPosition());
		humanReadableDateLabel->setPositionY(humanReadableDateLabel->getPositionY() - .85f - (dateLabel->getContentHeight() / 2.f));
	}
	bool init(GJComment* comment, bool p1) {
		if (!CommentOptionsPopup::init(comment, p1)) return false;
		if (!this->m_mainLayer || !Utils::modEnabled()) return true;

		const auto fields = this->m_fields.self();
		fields->m_commentCell = Manager::getSharedInstance()->currentComment;
		Manager::getSharedInstance()->currentComment = nullptr;

		const bool isOwnComment = utils::string::toLower(comment->m_userName) == Manager::getSharedInstance()->ownUsername;
		constexpr float spriteScale = 1.35f;

		auto originalComment = modify_cast<MyCommentCell*>(fields->m_commentCell.data());
		auto originalCommentFields = originalComment->m_fields.self();

		CCSprite* copyButtonSprite = CCSprite::createWithSpriteFrameName("copy.png"_spr);
		copyButtonSprite->setScale(spriteScale);
		CCMenuItemSpriteExtra* copyStuffButton = CCMenuItemSpriteExtra::create(copyButtonSprite, this, menu_selector(MyCommentOptionsPopup::onVCTCopy));
		copyStuffButton->setID("copy-button"_spr);

		CCSprite* markAsHiddenSprite = CCSprite::createWithSpriteFrameName(originalCommentFields->isHidden ? "show.png"_spr : "hide.png"_spr);
		markAsHiddenSprite->setID("mark-as-hidden"_spr);
		CCSprite* markAsVisibleSprite = CCSprite::createWithSpriteFrameName(originalCommentFields->isHidden ? "hide.png"_spr : "show.png"_spr);
		markAsVisibleSprite->setID("mark-as-visible"_spr);
		CCMenuItemToggler* markAsHiddenToggler = CCMenuItemToggler::create(markAsHiddenSprite, markAsVisibleSprite, this, menu_selector(MyCommentOptionsPopup::onVCTHide));
		markAsHiddenToggler->setID("hidden-toggler"_spr);

		CCSprite* ignoreButtonSprite = CCSprite::createWithSpriteFrameName("ignore.png"_spr);
		ignoreButtonSprite->setScale(spriteScale);
		CCMenuItemSpriteExtra* ignoreButton = CCMenuItemSpriteExtra::create(ignoreButtonSprite, this, menu_selector(MyCommentOptionsPopup::onVCTIgnore));
		ignoreButton->setID("ignore-button"_spr);

		CCSprite* favoriteButtonSprite = CCSprite::createWithSpriteFrameName("favorite.png"_spr);
		favoriteButtonSprite->setScale(0.9f);
		CCMenuItemSpriteExtra* favoriteButton = CCMenuItemSpriteExtra::create(favoriteButtonSprite, this, menu_selector(MyCommentOptionsPopup::onVCTFavorite));
		favoriteButton->setID("favorite-button"_spr);

		CCSprite* translateButtonSprite = CCSprite::createWithSpriteFrameName("translate.png"_spr);
		translateButtonSprite->setScale(spriteScale);
		CCMenuItemSpriteExtra* translateButton = CCMenuItemSpriteExtra::create(translateButtonSprite, this, menu_selector(MyCommentOptionsPopup::onVCTTrans));
		translateButton->setID("translate-button"_spr);

		CCMenu* menu = CCMenu::create();
		if (Utils::getBool("copyCommentText")) menu->addChild(copyStuffButton);
		if (Utils::getBool("toggleCommentVisibility")) menu->addChild(markAsHiddenToggler);
		if (!isOwnComment && originalCommentFields->authorAccountID > 0) {
			if (Utils::getBool("ignorePeople")) menu->addChild(ignoreButton);
			if (Utils::getBool("favoriteUsers")) menu->addChild(favoriteButton);
		}
		if (Utils::getBool("translateComments")) menu->addChild(translateButton);

		menu->setContentWidth(200.f);
		menu->setPosition(this->m_mainLayer->getContentSize() / 2.f);
		menu->setAnchorPoint({.5f, 1.f});
		menu->setScale(Utils::getBool("largerButtons") ? 1.2f : 1.f);
		menu->setID(MENU_ID);

		CCLabelBMFont* fakeLabel = CCLabelBMFont::create(" ", "chatFont.fnt");
		fakeLabel->setVisible(false);
		fakeLabel->setID(REPLACEMENT_ID);
		if (Utils::getBool("blendingComments")) fakeLabel->setBlendFunc({GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA});
		this->m_mainLayer->addChild(fakeLabel);

		Manager* manager = Manager::getSharedInstance();

		if (Utils::getBool("favoriteUsers") && Utils::contains<int>(manager->favoriteUsers, originalCommentFields->authorAccountID) && !isOwnComment) {
			this->recolorCellBackground();
			MyCommentOptionsPopup::hideButtons(menu);
		} else if (Utils::getBool("ignorePeople") && Utils::contains<int>(manager->ignoredUsers, originalCommentFields->authorAccountID) && !isOwnComment) {
			MyCommentOptionsPopup::passiveHidingComment("Comment from someone you ignored");
			MyCommentOptionsPopup::hideButtons(menu);
			MyCommentOptionsPopup::obfuscateUser();
		} else if (Utils::getBool("personalFilter") && !isOwnComment && string::containsAny(string::toLower(originalCommentFields->originalCommentText), manager->dislikedWords)) {
			MyCommentOptionsPopup::passiveHidingComment("Comment contains word(s) you dislike");
			MyCommentOptionsPopup::hideButtons(menu, false);
		} else if (Utils::getBool("hideRoleplay") && !isOwnComment) { // roleplay filter (inaccurate?)
			int numAsterisks = 0;
			int numVerbs = 0;
			for (const std::string& word : string::split(string::toLower(originalCommentFields->originalCommentText), " ")) {
				if (utils::string::startsWith(word, "*")) {
					numAsterisks += 1;
				}

				if (numAsterisks % 2 == 0) continue;

				if (utils::string::endsWith(word, "ing") || utils::string::endsWith(word, "ed") || utils::string::endsWith(word, "s") || utils::string::endsWith(word, "es") || utils::string::endsWith(word, "ly")) {
					numVerbs += 1;
				}

				if (utils::string::endsWith(word, "ing*") || utils::string::endsWith(word, "ed*") || utils::string::endsWith(word, "s*") || utils::string::endsWith(word, "es*") || utils::string::endsWith(word, "ly*")) {
					numVerbs += 1;
					numAsterisks += 1;
				} else if (utils::string::endsWith(word, "*")) {
					numAsterisks += 1;
				}
			}
			if (numAsterisks > 1 && numVerbs > 0) {
				MyCommentOptionsPopup::passiveHidingComment("Comment contains concerning roleplay");
				MyCommentOptionsPopup::hideButtons(menu, false);
			}
		}

		if (originalCommentFields->isHidden) {
			MyCommentOptionsPopup::passiveHidingComment("Comment was hidden manually", false);
		}

		menu->setLayout(RowLayout::create()->setGap(-2.f)->setDefaultScaleLimits(.5f, 1.f)->ignoreInvisibleChildren(true));
		menu->setPositionY(menu->getPositionY() - (this->m_mainLayer->getChildByType<CCScale9Sprite>(0)->getContentHeight() / 2.f) - (menu->getContentHeight() / 3.f));
		this->m_mainLayer->addChild(menu);

		if (Utils::getBool("humanHumanReadableTimestamps")) MyCommentOptionsPopup::addTheHumanHumanReadableTimestamp();

		return true;
	}
	void obfuscateUser() {
		const auto origComment = modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data());
		if (!origComment || !this->m_mainLayer || !Utils::getBool("obfuscateIgnored") || !Utils::modEnabled() || Manager::getSharedInstance()->doNotHighlight || origComment->m_accountComment) return;

		CCLabelBMFont* usernameLabel = nullptr;
		for (CCNode* childNode : this->m_mainLayer->getChildrenExt<CCNode>()) {
			if (geode::cocos::getObjectName(childNode) != "CCLabelBMFont" && geode::cocos::getObjectName(childNode) != "cocos2d::CCLabelBMFont") continue;
			if (static_cast<CCLabelBMFont*>(childNode)->getString() == this->m_comment->m_userName || static_cast<CCLabelBMFont*>(childNode)->getString() == origComment->m_comment->m_userName) {
				usernameLabel = static_cast<CCLabelBMFont*>(childNode);
				break;
			}
		}

		if (!usernameLabel) return log::info("[commentoptionspopup, obfuscateUser] could not find username");

		const std::string& ssn = utils::numToString(origComment->m_fields->authorAccountID);
		const std::string& lastFourSSN = ssn.length() > 4 ? ssn.substr(ssn.length() - 4) : ssn;
		usernameLabel->setString(fmt::format("IgnoredUser{}", lastFourSSN).c_str());
	}
	void passiveHidingComment(const std::string_view reason, const bool passDownToCommentCell = true) {
		if (!Utils::modEnabled() || !this->m_mainLayer) return;
		const auto origComment = modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data());
		if (!origComment) return;
		if (!this->m_mainLayer->getChildByID("comment-text-area-label") || !this->m_mainLayer->getChildByType<TextArea>(0) || (this->m_mainLayer->getChildByType<TextArea>(0) != this->m_mainLayer->getChildByID("comment-text-area-label"))) return;
		auto origCommentNode = this->m_mainLayer->getChildByID("comment-text-area-label");
		CCNode* tempNode = nullptr;
		if (const auto fakeLabel = this->m_mainLayer->getChildByID(REPLACEMENT_ID)) {
			tempNode = fakeLabel;
			static_cast<CCLabelBMFont*>(fakeLabel)->setString(formattedReason);
			fakeLabel->setVisible(origComment->m_fields->isHidden);
			origCommentNode->setVisible(!origComment->m_fields->isHidden);
			fakeLabel->setPosition(origCommentNode->getPosition());
			fakeLabel->setAnchorPoint(origCommentNode->getAnchorPoint());
		}
		if (const auto highlight = this->m_mainLayer->getChildByID(FAVORITE_USER_HIGHLIGHT)) {
			highlight->setVisible(!origComment->m_fields->isHidden);
		}
		if (passDownToCommentCell) {
			origComment->hideCommentVCT(reason);
		} else {
			if (tempNode) tempNode->setVisible(origComment->m_fields->isHidden);
			origCommentNode->setVisible(!origComment->m_fields->isHidden);
		}
	}
	static void hideButtons(CCNode* node, const bool hideIgnoreAndFavoriteButtons = true) {
		if (!Utils::modEnabled() || !node) return;
		if (Utils::getBool("toggleCommentVisibility")) {
			if (CCNode* hideToggler = node->getChildByIDRecursive("hidden-toggler"_spr)) {
				hideToggler->setVisible(false);
			}
		}
		if (Utils::getBool("ignorePeople") && hideIgnoreAndFavoriteButtons) {
			if (CCNode* ignoreButton = node->getChildByIDRecursive("ignore-button"_spr)) {
				ignoreButton->setVisible(false);
			}
		}
		if (Utils::getBool("favoriteUsers") && hideIgnoreAndFavoriteButtons) {
			if (CCNode *favoriteButton = node->getChildByIDRecursive("favorite-button"_spr)) {
				favoriteButton->setVisible(false);
			}
		}
		node->updateLayout();
	}
	void recolorCellBackground() {
		const auto origComment = modify_cast<MyCommentCell*>(this->m_fields->m_commentCell.data());
		if (!Utils::modEnabled() || !Utils::getBool("favoriteUsers") || !this->m_mainLayer || this->m_mainLayer->getChildByID(FAVORITE_USER_HIGHLIGHT) || Manager::getSharedInstance()->doNotHighlight || origComment->m_accountComment || (!this->m_mainLayer->getChildByID("background") || !this->m_mainLayer->getChildByType<CCScale9Sprite>(0) || (this->m_mainLayer->getChildByID("background") != this->m_mainLayer->getChildByType<CCScale9Sprite>(0)))) return;
		const bool isHidden = !origComment->m_fields->isHidden;
		CCScale9Sprite* bg = this->m_mainLayer->getChildByType<CCScale9Sprite>(0);
		CCLayerColor* highlight = CCLayerColor::create(Utils::getColorAlpha("favoriteUserColor"));
		highlight->setContentSize({bg->getContentWidth(), bg->getContentHeight()});
		highlight->setAnchorPoint({.5f, .5f});
		highlight->ignoreAnchorPointForPosition(false);
		highlight->setID(FAVORITE_USER_HIGHLIGHT);
		bg->setZOrder(bg->getZOrder() - 2);
		highlight->setZOrder(bg->getZOrder() + 2);
		highlight->setPosition(bg->getPosition());
		this->m_mainLayer->addChild(highlight);
		return highlight->setVisible(isHidden);
	}
};
