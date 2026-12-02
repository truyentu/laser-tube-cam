#include <gtest/gtest.h>
#include <core/document_state.h>

using namespace ltc;

TEST(DocumentState, DirtyMarkerTracksCommittedContentOnly) {
  DocumentState state;
  EXPECT_FALSE(state.isDirty());
  state.markDerivedOperation();
  EXPECT_FALSE(state.isDirty());
  state.markContentChanged();
  EXPECT_TRUE(state.isDirty());
  state.markDerivedOperation();
  EXPECT_TRUE(state.isDirty());
}

TEST(DocumentState, SaveOldRevisionCannotCleanNewerContent) {
  DocumentState state;
  const auto oldToken = state.token();
  state.markContentChanged();
  EXPECT_FALSE(state.commitSave(oldToken));
  EXPECT_TRUE(state.isDirty());
  const auto currentToken = state.token();
  EXPECT_TRUE(state.commitSave(currentToken));
  EXPECT_FALSE(state.isDirty());
  EXPECT_EQ(state.savedRevision(), state.contentRevision());
}

TEST(DocumentState, NewAndOpenRejectTokensFromPreviousGeneration) {
  DocumentState state;
  const auto oldToken = state.token();
  state.newProject();
  EXPECT_NE(state.generation(), oldToken.generation);
  EXPECT_FALSE(state.accepts(oldToken));

  const auto newToken = state.token();
  CamProject loaded;
  loaded.id = "loaded-project";
  state.openProject(loaded);
  EXPECT_NE(state.generation(), newToken.generation);
  EXPECT_FALSE(state.accepts(newToken));
  EXPECT_EQ(state.project().id, "loaded-project");
  EXPECT_FALSE(state.isDirty());
}

TEST(DocumentState, GenerationAndRevisionDoNotWrap) {
  DocumentState state;
  EXPECT_EQ(state.generation(), 1u);
  EXPECT_EQ(state.contentRevision(), 0u);
}

TEST(DocumentState, InvalidNewAndOpenPreserveDocumentAndSaveFence) {
  DocumentState state;
  state.markContentChanged();
  const auto before = state.project();
  const auto token = state.token();
  const auto saved = state.savedRevision();
  CamProject invalid;
  invalid.id.clear();
  EXPECT_THROW(state.newProject(invalid), CamProjectError);
  EXPECT_EQ(state.project(), before);
  EXPECT_EQ(state.token(), token);
  EXPECT_EQ(state.savedRevision(), saved);
  EXPECT_TRUE(state.isDirty());
  EXPECT_THROW(state.openProject(invalid), CamProjectError);
  EXPECT_EQ(state.project(), before);
  EXPECT_EQ(state.token(), token);
  EXPECT_EQ(state.savedRevision(), saved);
  EXPECT_THROW(DocumentState{invalid}, CamProjectError);
}
