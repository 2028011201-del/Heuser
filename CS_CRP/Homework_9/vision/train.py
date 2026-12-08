import argparse
import json
import os
import random
from pathlib import Path

import numpy as np
import torch
from torch import nn
from torch.utils.data import DataLoader, Subset
from torchvision import datasets, transforms, models
from sklearn.model_selection import train_test_split
from sklearn.metrics import accuracy_score, confusion_matrix


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--data-dir", default="dataset-resized")
    parser.add_argument("--output-dir", default="CS_CRP/Homework_9/vision/model")
    parser.add_argument("--epochs", type=int, default=6)
    args = parser.parse_args()

    random.seed(42)
    np.random.seed(42)
    torch.manual_seed(42)
    torch.set_num_threads(max(1, min(4, os.cpu_count() or 1)))

    data_dir = Path(args.data_dir)
    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)

    train_tf = transforms.Compose([
        transforms.Resize(180),
        transforms.RandomResizedCrop(160, scale=(0.72, 1.0)),
        transforms.RandomHorizontalFlip(),
        transforms.ColorJitter(brightness=0.15, contrast=0.15, saturation=0.12),
        transforms.ToTensor(),
        transforms.Normalize([0.485, 0.456, 0.406], [0.229, 0.224, 0.225]),
    ])
    eval_tf = transforms.Compose([
        transforms.Resize(180),
        transforms.CenterCrop(160),
        transforms.ToTensor(),
        transforms.Normalize([0.485, 0.456, 0.406], [0.229, 0.224, 0.225]),
    ])

    base = datasets.ImageFolder(data_dir)
    if len(base.classes) != 6:
        raise RuntimeError(f"Expected six TrashNet folders, found {base.classes}")
    targets = np.array(base.targets)
    indices = np.arange(len(targets))
    train_idx, test_idx = train_test_split(
        indices, test_size=0.20, random_state=42, stratify=targets
    )
    train_ds = Subset(datasets.ImageFolder(data_dir, transform=train_tf), train_idx)
    test_ds = Subset(datasets.ImageFolder(data_dir, transform=eval_tf), test_idx)
    train_loader = DataLoader(train_ds, batch_size=32, shuffle=True, num_workers=2)
    test_loader = DataLoader(test_ds, batch_size=32, shuffle=False, num_workers=2)

    weights = models.MobileNet_V3_Small_Weights.DEFAULT
    model = models.mobilenet_v3_small(weights=weights)
    for parameter in model.features.parameters():
        parameter.requires_grad = False
    model.classifier[3] = nn.Linear(model.classifier[3].in_features, len(base.classes))

    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    model.to(device)
    optimizer = torch.optim.AdamW(model.classifier.parameters(), lr=0.001, weight_decay=0.0005)
    criterion = nn.CrossEntropyLoss()

    for epoch in range(args.epochs):
        model.train()
        running_loss = 0.0
        for images, labels in train_loader:
            images, labels = images.to(device), labels.to(device)
            optimizer.zero_grad()
            logits = model(images)
            loss = criterion(logits, labels)
            loss.backward()
            optimizer.step()
            running_loss += loss.item() * images.size(0)
        print(f"Epoch {epoch + 1}/{args.epochs} - train loss: {running_loss / len(train_ds):.4f}", flush=True)

    model.eval()
    all_true, all_pred = [], []
    with torch.no_grad():
        for images, labels in test_loader:
            logits = model(images.to(device))
            predictions = logits.argmax(1).cpu().numpy()
            all_pred.extend(predictions.tolist())
            all_true.extend(labels.numpy().tolist())

    accuracy = float(accuracy_score(all_true, all_pred))
    print(f"Held-out test accuracy: {accuracy:.4f}", flush=True)

    model.cpu().eval()
    dummy = torch.zeros(1, 3, 160, 160)
    onnx_path = output_dir / "waste-classifier.onnx"
    torch.onnx.export(
        model, dummy, str(onnx_path), input_names=["images"],
        output_names=["logits"], opset_version=17,
        do_constant_folding=True, dynamo=False
    )
    size_bytes = onnx_path.stat().st_size
    if size_bytes >= 50 * 1024 * 1024:
        raise RuntimeError(f"Model is too large: {size_bytes} bytes")

    metrics = {
        "classes": base.classes,
        "test_accuracy": accuracy,
        "test_images": len(test_idx),
        "model_size_bytes": size_bytes,
        "confusion_matrix": confusion_matrix(all_true, all_pred).tolist(),
        "dataset": "TrashNet (Gary Thung and Mindy Yang)",
        "split": "80/20 stratified, random_state=42",
        "architecture": "MobileNetV3-Small, frozen ImageNet backbone, trained six-class head",
        "input_size": "160x160 RGB",
    }
    (output_dir / "metrics.json").write_text(json.dumps(metrics, indent=2) + "\n")
    print(f"Exported {onnx_path} ({size_bytes / 1048576:.2f} MB)", flush=True)


if __name__ == "__main__":
    main()

# Training entry point for the Homework 11 GitHub Actions pipeline.
