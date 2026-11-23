#pragma once

class RoomProgress {
public:
    RoomProgress(int& score, int roomNumber, int targetLines);

    void recordClearedLines(int count);
    bool isCleared() const;
    int score() const { return score_; }
    int lines() const { return lines_; }
    int targetLines() const { return targetLines_; }

private:
    int& score_;  // GameContext의 누적 점수
    int pointsPerLine_;
    int targetLines_;
    int lines_ = 0;
};
